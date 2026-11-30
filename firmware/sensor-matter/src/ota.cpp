/*
 * Replaces Nordic's samples/matter/common/src/dfu/ota/ota_util.cpp, which
 * confirms a new image at the start of Matter init. Requestor setup is theirs.
 *
 * Copyright (c) 2022 Nordic Semiconductor ASA
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */
#include "ota.h"
#include "dfu/ota/ota_util.h"

#include <app/clusters/ota-requestor/BDXDownloader.h>
#include <app/clusters/ota-requestor/DefaultOTARequestor.h>
#include <app/clusters/ota-requestor/DefaultOTARequestorDriver.h>
#include <app/clusters/ota-requestor/DefaultOTARequestorStorage.h>
#include <app/server/Server.h>
#include <platform/CHIPDeviceLayer.h>
#include <zephyr/dfu/mcuboot.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/reboot.h>

using namespace chip;
using namespace chip::DeviceLayer;

namespace
{
DefaultOTARequestorStorage sOTARequestorStorage;
DefaultOTARequestorDriver sOTARequestorDriver;
chip::BDXDownloader sBDXDownloader;
chip::DefaultOTARequestor sOTARequestor;

constexpr int kCheckSeconds = 10;
constexpr int kDeadlineSeconds = CONFIG_SENSOR_OTA_CONFIRM_SECONDS;
bool sPending, sSampleOk;
k_timer sCheckTimer;

/* Matter thread. */
void Check(intptr_t)
{
	if (!sPending) {
		return;
	}
	if (sSampleOk && ConnectivityMgr().IsThreadAttached()) {
		if (boot_write_img_confirmed() == 0) {
			sPending = false;
			k_timer_stop(&sCheckTimer);
			Nrf::Matter::GetOTAImageProcessor().SetImageConfirmed();
			ChipLogProgress(SoftwareUpdate, "New firmware image confirmed");
		}
		return;
	}
	if (k_uptime_get() > kDeadlineSeconds * MSEC_PER_SEC) {
		ChipLogError(SoftwareUpdate, "New firmware image not proven; rebooting to revert");
		sys_reboot(SYS_REBOOT_COLD);
	}
}
} /* namespace */

void OtaSampleSucceeded()
{
	sSampleOk = !IS_ENABLED(CONFIG_SENSOR_OTA_TEST_NEVER_CONFIRM);
}

namespace Nrf::Matter
{
OTAImageProcessorImpl &GetOTAImageProcessor()
{
	static OTAImageProcessorBaseImpl sOTAImageProcessor;
	return sOTAImageProcessor;
}

void InitBasicOTARequestor()
{
	VerifyOrReturn(GetRequestorInstance() == nullptr);

	OTAImageProcessorImpl &imageProcessor = GetOTAImageProcessor();
	imageProcessor.SetOTADownloader(&sBDXDownloader);
	sBDXDownloader.SetImageProcessorDelegate(&imageProcessor);
	sOTARequestorStorage.Init(Server::GetInstance().GetPersistentStorage());
	sOTARequestor.Init(Server::GetInstance(), sOTARequestorStorage, sOTARequestorDriver, sBDXDownloader);
	chip::SetRequestorInstance(&sOTARequestor);
	sOTARequestorDriver.Init(&sOTARequestor, &imageProcessor);
}

/* Called by Nordic's Matter init. Only a test swap (REVERT) needs proving; an
 * image flashed over SWD or already confirmed has nothing pending. */
void OtaConfirmNewImage()
{
	if (mcuboot_swap_type() != BOOT_SWAP_TYPE_REVERT || boot_is_img_confirmed()) {
		return;
	}
	sPending = true;
	k_timer_init(
		&sCheckTimer, [](k_timer *) { (void)PlatformMgr().ScheduleWork(Check); }, nullptr);
	k_timer_start(&sCheckTimer, K_SECONDS(kCheckSeconds), K_SECONDS(kCheckSeconds));
}
} /* namespace Nrf::Matter */
