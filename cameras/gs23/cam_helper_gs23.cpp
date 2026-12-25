/* SPDX-License-Identifier: BSD-2-Clause */

#include "cam_helper.h"

using namespace RPiController;

class CamHelperGs23 : public CamHelper
{
public:
	CamHelperGs23();
	uint32_t gainCode(double gain) const override;
	double gain(uint32_t gainCode) const override;

private:
	static constexpr int frameIntegrationDiff = 50;
};

CamHelperGs23::CamHelperGs23()
	: CamHelper({}, frameIntegrationDiff)
{
}

uint32_t CamHelperGs23::gainCode(double gain) const
{
	if (gain < 1.0)
		gain = 1.0;
	if (gain > 8.0)
		gain = 8.0;
	return static_cast<uint32_t>(1024.0 - 1024.0 / gain + 0.5);
}

double CamHelperGs23::gain(uint32_t gainCode) const
{
	if (gainCode > 896)
		gainCode = 896;
	return 1024.0 / (1024.0 - gainCode);
}

static CamHelper *create()
{
	return new CamHelperGs23();
}

static RegisterCamHelper reg("gs23", &create);
