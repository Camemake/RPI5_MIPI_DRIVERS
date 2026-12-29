/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Camera helper for the AR0234CS.
 * Analogue gain is (2^coarse) * (1 + fine/16) from 0x3060.
 * Exposure is a line count.
 */

#include "cam_helper.h"

using namespace RPiController;

class CamHelperAr0234cs : public CamHelper
{
public:
	CamHelperAr0234cs();
	uint32_t gainCode(double gain) const override;
	double gain(uint32_t gainCode) const override;

private:
	static constexpr int frameIntegrationDiff = 8;
};

CamHelperAr0234cs::CamHelperAr0234cs()
	: CamHelper({}, frameIntegrationDiff)
{
}

uint32_t CamHelperAr0234cs::gainCode(double gain) const
{
	unsigned int coarse = 0;
	unsigned int fine;

	if (gain < 1.0)
		gain = 1.0;
	if (gain > 16.0)
		gain = 16.0;
	while (coarse < 4 && gain >= 2.0 * (1u << coarse))
		coarse++;
	fine = static_cast<unsigned int>((gain / (1u << coarse) - 1.0) * 16.0 + 0.5);
	if (fine > 15)
		fine = 15;
	return (coarse << 4) | fine;
}

double CamHelperAr0234cs::gain(uint32_t gainCode) const
{
	unsigned int coarse = (gainCode >> 4) & 0x7;
	unsigned int fine = gainCode & 0xf;

	if (coarse > 4)
		coarse = 4;
	return (1u << coarse) * (1.0 + fine / 16.0);
}

static CamHelper *create()
{
	return new CamHelperAr0234cs();
}

static RegisterCamHelper reg("ar0234cs", &create);
