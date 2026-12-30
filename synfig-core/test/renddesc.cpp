/* === S Y N F I G ========================================================= */
/*! \file renddesc.cpp
**  \brief Test RendDesc class
**
** Copyright (c) 2002 Robert B. Quattlebaum Jr.
** Copyright (c) 2008 Chris Moore
**
** This file is part of Synfig.
**
** Synfig is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 2 of the License, or
** (at your option) any later version.
**
** Synfig is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with Synfig.  If not, see <https://www.gnu.org/licenses/>.
**
** ========================================================================= */

/* === H E A D E R S ======================================================= */

#include <synfig/renddesc.h>

#include "test_base.h"

/* === M A C R O S ========================================================= */

using namespace synfig;

/* === C L A S S E S ======================================================= */

// The default RendDesc is 480x270 with tl (-4, 2.25) and br (4, -2.25),
// so its span is hypot(8, 4.5). Linked width/height in the GUI clears
// PX_ASPECT, which used to keep the span from following a linked resize
// even when "Image Span" was not locked (issue #3442).
void test_renddesc_linked_width_scales_span_when_span_not_locked()
{
	RendDesc desc;
	desc.set_pixel_ratio(desc.get_w(), desc.get_h());
	desc.set_flags(RendDesc::LINK_IM_ASPECT);
	Real span = desc.get_span();

	desc.set_w(960);

	ASSERT_EQUAL(960, desc.get_w())
	ASSERT_EQUAL(540, desc.get_h())
	ASSERT_APPROX_EQUAL_MICRO(2*span, desc.get_span())
}

void test_renddesc_linked_height_scales_span_when_span_not_locked()
{
	RendDesc desc;
	desc.set_pixel_ratio(desc.get_w(), desc.get_h());
	desc.set_flags(RendDesc::LINK_IM_ASPECT);
	Real span = desc.get_span();

	desc.set_h(540);

	ASSERT_EQUAL(960, desc.get_w())
	ASSERT_EQUAL(540, desc.get_h())
	ASSERT_APPROX_EQUAL_MICRO(2*span, desc.get_span())
}

void test_renddesc_linked_width_keeps_span_when_span_locked()
{
	RendDesc desc;
	desc.set_pixel_ratio(desc.get_w(), desc.get_h());
	desc.set_flags(RendDesc::LINK_IM_ASPECT|RendDesc::IM_SPAN);
	Real span = desc.get_span();

	desc.set_w(960);

	ASSERT_EQUAL(960, desc.get_w())
	ASSERT_EQUAL(540, desc.get_h())
	ASSERT_APPROX_EQUAL_MICRO(span, desc.get_span())
}

/* === E N T R Y P O I N T ================================================= */

int main() {

	TEST_SUITE_BEGIN()
	TEST_FUNCTION(test_renddesc_linked_width_scales_span_when_span_not_locked)
	TEST_FUNCTION(test_renddesc_linked_height_scales_span_when_span_not_locked)
	TEST_FUNCTION(test_renddesc_linked_width_keeps_span_when_span_locked)
	TEST_SUITE_END()

	return tst_exit_status;
}
