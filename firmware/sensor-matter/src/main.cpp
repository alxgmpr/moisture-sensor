/* Matter-over-Thread image for the BL54L15 sensor board. The device stays in
 * System ON as a sleepy end device and measures on a timer. */
#include "app/matter_init.h"
#include "app/task_executor.h"

#include <app-common/zap-generated/attributes/Accessors.h>
#include <platform/CHIPDeviceLayer.h>
#include <platform/DeviceInstanceInfoProvider.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/reboot.h>

extern "C" {
#include "board_power.h"
#include "config.h"
}
#include "ota.h"
#include "soil.h"

LOG_MODULE_REGISTER(app, CONFIG_CHIP_APP_LOG_LEVEL);

using namespace ::chip;
using namespace ::chip::app;

namespace
{
constexpr EndpointId kTemperatureEndpoint = 1;
constexpr EndpointId kHumidityEndpoint = 2;
constexpr EndpointId kPowerEndpoint = 0;
sensor_sample sPublished; /* Written by the app thread, read by the Matter thread. */
uint16_t sRestMv;
k_timer sTimer;

/* Per-board moisture endpoints in fF, matched to the factory-data serial number.
 * dry = probe in open air; wet = probe in water up to the depth marks.
 * SENSE1 is endpoint 3, SENSE2 endpoint 4. Unlisted boards use the Kconfig defaults.
 *
 * Measured 2026-12-08 with 0.1.5, which reported 1000 + 40 fF per percent, so
 * each endpoint is ±20 fF. Two consecutive 15-minute reports agreed in air and
 * in water. To recalibrate a board, put its row back to { 1000, 1000 },
 * { 5000, 5000 } and repeat. */
struct Calibration {
	const char *serial;
	int32_t dry[2];
	int32_t wet[2];
};
constexpr Calibration kCalibration[] = {
	{ "SOIL-0001", { 2000, 2040 }, { 3200, 3160 } },
	{ "SOIL-0002", { 2040, 2080 }, { 3400, 3360 } },
	{ "SOIL-0003", { 2040, 2120 }, { 3360, 3320 } },
	{ "SOIL-0004", { 2040, 2080 }, { 3320, 3280 } },
};
constexpr Calibration kDefaultCalibration = {
	nullptr,
	{ CONFIG_SENSOR_SENSE1_DRY_FF, CONFIG_SENSOR_SENSE2_DRY_FF },
	{ CONFIG_SENSOR_SENSE1_WET_FF, CONFIG_SENSOR_SENSE2_WET_FF },
};

/* Matter thread: the factory-data provider is not safe to call from elsewhere. */
const Calibration &BoardCalibration()
{
	static const Calibration *sCal; /* Set once the serial number has been read. */
	if (!sCal) {
		char serial[DeviceLayer::ConfigurationManager::kMaxSerialNumberLength + 1] = {};
		if (DeviceLayer::GetDeviceInstanceInfoProvider()->GetSerialNumber(serial, sizeof serial) !=
		    CHIP_NO_ERROR) {
			return kDefaultCalibration;
		}
		sCal = &kDefaultCalibration;
		for (const Calibration &c : kCalibration) {
			if (strcmp(c.serial, serial) == 0) {
				sCal = &c;
			}
		}
	}
	return *sCal;
}

/* Matter thread. Fields the sample did not validate are published as null. */
void Publish(intptr_t)
{
	const sensor_sample s = sPublished;
	using namespace Clusters;
	if (s.valid & SENSOR_VALID_ENVIRONMENT) {
		TemperatureMeasurement::Attributes::MeasuredValue::Set(kTemperatureEndpoint, s.temperature_cc);
		RelativeHumidityMeasurement::Attributes::MeasuredValue::Set(kHumidityEndpoint, s.humidity_cpct);
	} else {
		TemperatureMeasurement::Attributes::MeasuredValue::SetNull(kTemperatureEndpoint);
		RelativeHumidityMeasurement::Attributes::MeasuredValue::SetNull(kHumidityEndpoint);
	}
	const Calibration &cal = BoardCalibration();
	for (unsigned ch = 0; ch < 2; ch++) {
		bool ok = s.valid & (ch ? SENSOR_VALID_SENSE2 : SENSOR_VALID_SENSE1);
		uint16_t cpct = sensor_moisture(s.capacitance_ff[ch], cal.dry[ch], cal.wet[ch]);
		SoilSet(ch, ok ? MakeOptional(static_cast<Percent>((cpct + 50) / 100)) : Optional<Percent>());
	}
	if (sRestMv) {
		/* Voltage and percent come from the resting reading; a CR2032 sags under the
		 * sensing load and recovers. ponytail: provisional light-load curve, not
		 * measured on this board; replace after a discharge test. */
		static const struct { uint16_t mv; uint8_t pct; } curve[] = {
			{ 3000, 100 }, { 2900, 80 }, { 2800, 50 }, { 2700, 25 }, { 2600, 12 }, { 2400, 4 }, { 2000, 0 },
		};
		uint32_t mv = sRestMv, pct = 0;
		if (mv >= curve[0].mv) {
			pct = 100;
		} else {
			for (size_t i = 1; i < ARRAY_SIZE(curve); i++) {
				if (mv >= curve[i].mv) {
					pct = curve[i].pct + (mv - curve[i].mv) * (curve[i - 1].pct - curve[i].pct) /
								     (curve[i - 1].mv - curve[i].mv);
					break;
				}
			}
		}
		PowerSource::Attributes::BatVoltage::Set(kPowerEndpoint, mv);
		PowerSource::Attributes::BatPercentRemaining::Set(kPowerEndpoint, pct * 2); /* half-percent units */
		/* Warnings follow the loaded reading: that is what trips the 2.0 V supply gate. */
		uint32_t loaded = (s.valid & SENSOR_VALID_BATTERY) ? s.battery_mv : 0;
		PowerSource::Attributes::BatChargeLevel::Set(kPowerEndpoint,
							     loaded >= 2500 ? PowerSource::BatChargeLevelEnum::kOk :
							     loaded >= 2300 ? PowerSource::BatChargeLevelEnum::kWarning :
									      PowerSource::BatChargeLevelEnum::kCritical);
		PowerSource::Attributes::BatReplacementNeeded::Set(kPowerEndpoint, loaded < 2300);
	}
}

/* Application thread: I2C and PMIC sequencing never run in a callback. */
void Measure()
{
	sensor_sample sample = {};
	int rc = board_sample(&sample);

	LOG_INF("sample rc=%d valid=0x%x batt=%u mV t=%d cC rh=%u c%% c1=%d fF c2=%d fF", rc, sample.valid,
		sample.battery_mv, sample.temperature_cc, sample.humidity_cpct, (int)sample.capacitance_ff[0],
		(int)sample.capacitance_ff[1]);
	const sensor_fault *fault = board_fault();
	LOG_INF("fault err=%d addr=0x%02x reg=0x%02x observed=0x%04x", fault->error, fault->address, fault->reg,
		fault->observed);
	if (rc == 0) {
		OtaSampleSucceeded();
	}
	sPublished = sample;
	sRestMv = board_battery_rest_mv;
	DeviceLayer::PlatformMgr().ScheduleWork(Publish);
}

CHIP_ERROR Init()
{
	ReturnErrorOnFailure(Nrf::Matter::PrepareServer());
	/* ponytail: no Identify cluster handler; the board has nothing to blink. */
	return Nrf::Matter::StartServer();
}
} /* namespace */

int main()
{
	/* Within 60 s of MCUboot arming its PMIC watchdog, before any radio work. */
	int rc = board_power_init();
	if (rc) {
		LOG_ERR("power init failed %d", rc);
		k_msleep(1000);
		sys_reboot(SYS_REBOOT_COLD);
	}
	LOG_INF("boot retained=0x%02x stage=0x%02x pmic_reset=0x%02x batt=%u mV", board_boot[0], board_boot[1],
		board_boot[2], board_boot[3]);
	CHIP_ERROR err = Init();
	if (err != CHIP_NO_ERROR) {
		LOG_ERR("Matter init failed %" CHIP_ERROR_FORMAT, err.Format());
		return EXIT_FAILURE;
	}
	k_timer_init(
		&sTimer, [](k_timer *) { Nrf::PostTask([] { Measure(); }); }, nullptr);
	k_timer_start(&sTimer, K_NO_WAIT, K_SECONDS(CONFIG_SENSOR_CYCLE_SECONDS));
	while (true) {
		Nrf::DispatchNextTask();
	}
}
