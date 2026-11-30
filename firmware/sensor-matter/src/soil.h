#pragma once
#include <lib/core/DataModelTypes.h>
#include <lib/core/Optional.h>
/* Soil Measurement cluster on endpoints 3 (SENSE1) and 4 (SENSE2). Matter thread
 * only. A missing value publishes null. */
void SoilSet(unsigned channel, chip::Optional<chip::Percent> percent);
