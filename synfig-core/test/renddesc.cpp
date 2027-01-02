/* === S Y N F I G ========================================================= */
/*!	\file renddesc.cpp
**	\brief Test RendDesc
**
**	\legal
**	Copyright (c) 2026 Synfig contributors
**
**	This file is part of Synfig.
**
**	Synfig is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 2 of the License, or
**	(at your option) any later version.
**
**	Synfig is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with Synfig.  If not, see <https://www.gnu.org/licenses/>.
**	\endlegal
*/
/* ========================================================================= */

/* === H E A D E R S ======================================================= */

#include <synfig/renddesc.h>

#include "test_base.h"

using namespace synfig;

/* === P R O C E D U R E S ================================================= */

void
test_pixel_aspect_is_one_for_square_pixels()
{
	// Default 480x270 over a viewport 8 units wide and 4.5 units tall.
	RendDesc desc;
	ASSERT_APPROX_EQUAL(1.0, desc.get_pixel_aspect());
}

void
test_pixel_aspect_follows_pixel_width_over_height()
{
	// Same default viewport, twice as many vertical pixels: each pixel
	// is twice as wide as it is tall.
	RendDesc desc;
	desc.set_wh(480, 540);
	ASSERT_APPROX_EQUAL(2.0, desc.get_pixel_aspect());
}

void
test_pixel_aspect_when_pixels_are_taller_than_wide()
{
	RendDesc desc;
	desc.set_wh(960, 270);
	ASSERT_APPROX_EQUAL(0.5, desc.get_pixel_aspect());
}

void
test_pixel_aspect_uses_viewport_span()
{
	RendDesc desc;
	desc.set_tl_br(Point(0, 0), Point(4, -2));
	desc.set_wh(200, 200);
	ASSERT_APPROX_EQUAL(2.0, desc.get_pixel_aspect());
}

void
test_pixel_aspect_of_zero_dimensions_is_one()
{
	ASSERT_APPROX_EQUAL(1.0, RendDesc::zero().get_pixel_aspect());
}

/* === E N T R Y P O I N T ================================================= */

int main()
{
	TEST_SUITE_BEGIN()

	TEST_FUNCTION(test_pixel_aspect_is_one_for_square_pixels)
	TEST_FUNCTION(test_pixel_aspect_follows_pixel_width_over_height)
	TEST_FUNCTION(test_pixel_aspect_when_pixels_are_taller_than_wide)
	TEST_FUNCTION(test_pixel_aspect_uses_viewport_span)
	TEST_FUNCTION(test_pixel_aspect_of_zero_dimensions_is_one)

	TEST_SUITE_END()

	return tst_exit_status;
}
