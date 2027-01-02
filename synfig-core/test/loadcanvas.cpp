/* === S Y N F I G ========================================================= */
/*! \file loadcanvas.cpp
**  \brief Tests for canvas file loading
**
**  \legal
**  Copyright (c) 2026 Synfig contributors
**
**  This file is part of Synfig.
**
**  Synfig is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 2 of the License, or
**  (at your option) any later version.
**
**  Synfig is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with Synfig.  If not, see <https://www.gnu.org/licenses/>.
**  \endlegal
*/
/* ========================================================================= */

/* === H E A D E R S ======================================================= */

#include <synfig/loadcanvas.h>

#include "test_base.h"

#include <libxml++/libxml++.h>

#include <synfig/valuenodes/valuenode_bone.h>
#include <synfig/valuenodes/valuenode_bonelink.h>

using namespace synfig;

/* === P R O C E D U R E S ================================================= */

static Canvas::Handle
load_canvas(const std::string& contents, LoadingIssues& issues)
{
	xmlpp::DomParser parser;
	parser.parse_memory("<canvas version=\"1.2\">" + contents + "</canvas>");
	return open_canvas(parser.get_document()->get_root_node(), issues);
}

static std::string
bone_link_xml(const std::string& id, const std::string& bone_guid)
{
	return "<bone_link type=\"vector\" id=\"" + id + "\">"
		"<bone><bone_valuenode type=\"bone_object\" guid=\"" + bone_guid + "\"/></bone>"
		"<base_value><vector><x>1.0</x><y>2.0</y></vector></base_value>"
		"<translate><bool value=\"true\"/></translate>"
		"<rotate><bool value=\"true\"/></rotate>"
		"<skew><bool value=\"true\"/></skew>"
		"<scale_x><bool value=\"true\"/></scale_x>"
		"<scale_y><bool value=\"true\"/></scale_y>"
		"</bone_link>";
}

static const char* unknown_guid = "CC2E98B2504B3735FC50571686FFF789";

static void
test_bone_link_to_root_bone_loads_if_canvas_has_no_bones()
{
	LoadingIssues issues;
	Canvas::Handle canvas = load_canvas("<defs>" + bone_link_xml("link", unknown_guid) + "</defs>", issues);
	ASSERT(canvas);
	ASSERT_EQUAL(std::string(), issues.errors);

	auto link = ValueNode_BoneLink::Handle::cast_dynamic(canvas->find_value_node("link"));
	ASSERT(link);
	ValueNode_Bone::Handle bone = (*link->get_link("bone"))(0).get(ValueNode_Bone::Handle());
	ASSERT(bone == ValueNode_Bone::get_root_bone());
	ASSERT_VECTOR_APPROX_EQUAL(Vector(1, 2), (*link)(0).get(Vector()));
}

static void
test_bone_links_to_root_bone_do_not_share_bone_parameter()
{
	LoadingIssues issues;
	Canvas::Handle canvas = load_canvas("<defs>" + bone_link_xml("link1", unknown_guid)
		+ bone_link_xml("link2", unknown_guid) + "</defs>", issues);
	ASSERT(canvas);

	auto link1 = ValueNode_BoneLink::Handle::cast_dynamic(canvas->find_value_node("link1"));
	auto link2 = ValueNode_BoneLink::Handle::cast_dynamic(canvas->find_value_node("link2"));
	ASSERT(link1);
	ASSERT(link2);
	ASSERT(link1->get_link("bone") != link2->get_link("bone"));
}

static void
test_bone_link_to_unknown_bone_is_an_error_if_canvas_has_bones()
{
	LoadingIssues issues;
	Canvas::Handle canvas = load_canvas(
		"<bones>"
		"<bone_root type=\"bone_object\" guid=\"11111111111111111111111111111111\"/>"
		"<bone type=\"bone_object\" guid=\"22222222222222222222222222222222\">"
		"<name><string>Bone</string></name>"
		"<parent><bone_valuenode type=\"bone_object\" guid=\"11111111111111111111111111111111\"/></parent>"
		"<origin><vector><x>0.0</x><y>0.0</y></vector></origin>"
		"<angle><angle value=\"0.0\"/></angle>"
		"<scalelx><real value=\"1.0\"/></scalelx>"
		"<width><real value=\"0.1\"/></width>"
		"<scalex><real value=\"1.0\"/></scalex>"
		"<tipwidth><real value=\"0.1\"/></tipwidth>"
		"<bone_depth><real value=\"0.0\"/></bone_depth>"
		"<length><real value=\"1.0\"/></length>"
		"</bone>"
		"</bones>"
		"<defs>" + bone_link_xml("link", unknown_guid) + "</defs>", issues);
	ASSERT_FALSE(canvas);
	ASSERT(issues.errors.find("bone_valuenode") != std::string::npos);
}

/* === E N T R Y P O I N T ================================================= */

int main()
{
	Type::subsys_init();

	TEST_SUITE_BEGIN()

	TEST_FUNCTION(test_bone_link_to_root_bone_loads_if_canvas_has_no_bones);
	TEST_FUNCTION(test_bone_links_to_root_bone_do_not_share_bone_parameter);
	TEST_FUNCTION(test_bone_link_to_unknown_bone_is_an_error_if_canvas_has_bones);

	TEST_SUITE_END()

	return tst_exit_status;
}
