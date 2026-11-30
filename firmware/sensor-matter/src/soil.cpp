/* Soil Measurement is a code-driven cluster: the application owns the instances. */
#include "soil.h"

#include <app/clusters/soil-measurement-server/soil-measurement-cluster.h>
#include <app/server-cluster/ServerClusterInterfaceRegistry.h>
#include <data-model-providers/codegen/CodegenDataModelProvider.h>
#include <lib/support/logging/CHIPLogging.h>

using namespace chip;
using namespace chip::app;
using namespace chip::app::Clusters;
using namespace chip::app::Clusters::SoilMeasurement::Attributes;

namespace
{
constexpr EndpointId kFirstEndpoint = 3;
constexpr unsigned kChannels = 2;

/* ponytail: accuracy is a placeholder (10 points); replace after probe qualification. */
const Globals::Structs::MeasurementAccuracyRangeStruct::Type kAccuracy[] = {
	{ .rangeMin = 0, .rangeMax = 100, .percentMax = MakeOptional(static_cast<Percent100ths>(1000)) }
};
const SoilMoistureMeasurementLimits::TypeInfo::Type kLimits = {
	.measurementType = Globals::MeasurementTypeEnum::kSoilMoisture,
	.measured = true,
	.minMeasuredValue = 0,
	.maxMeasuredValue = 100,
	.accuracyRanges = DataModel::List<const Globals::Structs::MeasurementAccuracyRangeStruct::Type>(kAccuracy)
};
LazyRegisteredServerCluster<SoilMeasurementCluster> sServers[kChannels];
} /* namespace */

void emberAfSoilMeasurementClusterInitCallback(EndpointId endpoint)
{
	VerifyOrReturn(endpoint >= kFirstEndpoint && endpoint < kFirstEndpoint + kChannels);
	auto &server = sServers[endpoint - kFirstEndpoint];
	server.Create(endpoint, kLimits);
	if (CodegenDataModelProvider::Instance().Registry().Register(server.Registration()) != CHIP_NO_ERROR) {
		ChipLogError(AppServer, "Soil cluster registration failed on endpoint %u", endpoint);
	}
}

void emberAfSoilMeasurementClusterShutdownCallback(EndpointId endpoint)
{
	VerifyOrReturn(endpoint >= kFirstEndpoint && endpoint < kFirstEndpoint + kChannels);
	auto &server = sServers[endpoint - kFirstEndpoint];
	(void)CodegenDataModelProvider::Instance().Registry().Unregister(&server.Cluster());
	server.Destroy();
}

void SoilSet(unsigned channel, Optional<Percent> percent)
{
	VerifyOrReturn(channel < kChannels && sServers[channel].IsConstructed());
	SoilMoistureMeasuredValue::TypeInfo::Type value;
	if (percent.HasValue()) {
		value.SetNonNull(percent.Value());
	}
	(void)sServers[channel].Cluster().SetSoilMoistureMeasuredValue(value);
}
