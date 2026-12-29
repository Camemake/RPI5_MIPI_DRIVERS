/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Camera helper for the SC233HGS.
 * Analogue gain code 0x40 is 1.0. Exposure is a line count.
 */

#include "cam_helper.h"

using namespace RPiController;

class CamHelperSc233hgs : public CamHelper
{
public:
	CamHelperSc233hgs();
	uint32_t gainCode(double gain) const override;
	double gain(uint32_t gainCode) const override;

private:
	static constexpr int frameIntegrationDiff = 8;
};

CamHelperSc233hgs::CamHelperSc233hgs()
	: CamHelper({}, frameIntegrationDiff)
{
}

uint32_t CamHelperSc233hgs::gainCode(double gain) const
{
	if (gain < 1.0)
		gain = 1.0;
	if (gain > 3.98)
		gain = 3.98;
	return static_cast<uint32_t>(gain * 64.0 + 0.5);
}

double CamHelperSc233hgs::gain(uint32_t gainCode) const
{
	if (gainCode < 0x40)
		gainCode = 0x40;
	if (gainCode > 0xff)
		gainCode = 0xff;
	return gainCode / 64.0;
}

static CamHelper *create()
{
	return new CamHelperSc233hgs();
}

static RegisterCamHelper reg("sc233hgs", &create);
