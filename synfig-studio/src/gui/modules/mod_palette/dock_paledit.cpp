/* === S Y N F I G ========================================================= */
/*!	\file modules/mod_palette/dock_paledit.cpp
**	\brief Template File
**
**	\legal
**	Copyright (c) 2002-2005 Robert B. Quattlebaum Jr., Adrian Bentley
**	Copyright (c) 2007 Chris Moore
**	Copyright (c) 2010 Nikita Kitaev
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

#ifdef USING_PCH
#	include "pch.h"
#else
#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif
#include "dock_paledit.h"

#include <errno.h>
#include <sys/stat.h>

#include <gtkmm/messagedialog.h>
#include <gtkmm/image.h>
#include <gtkmm/imagemenuitem.h>
#include <gtkmm/menu.h>
#include <gtkmm/stylecontext.h>

#include <gui/app.h>
#include <gui/canvasview.h>
#include <gui/dialogs/dialog_color.h>
#include <gui/localization.h>
#include <gui/widgets/widget_color.h>

#include <synfig/filesystemnative.h>
#include <synfig/general.h>
#include <synfigapp/main.h>
#include <synfigapp/uimanager.h>

#endif

studio::Dock_PalEdit* studio::Dock_PalEdit::instance = nullptr;

/* === U S I N G =========================================================== */

using namespace synfig;
using namespace studio;

/* === M A C R O S ========================================================= */

/* === G L O B A L S ======================================================= */
static constexpr const char* default_palette_filename = "default.spal";

/*
class studio::PaletteSettings : public synfigapp::Settings
{
	Dock_PalEdit* dialog_palette;
	synfig::String name;
public:
	PaletteSettings(Dock_PalEdit* window,const synfig::String& name):
		dialog_palette(window),
		name(name)
	{
		dialog_palette->dialog_settings.add_domain(this,name);
	}

	virtual ~PaletteSettings()
	{
		dialog_palette->dialog_settings.remove_domain(name);
	}

	virtual bool get_value(const synfig::String& key, synfig::String& value)const override
	{
		int i(atoi(key.c_str()));
		if(i<0 || i>=dialog_palette->size())
			return false;
		Color c(dialog_palette->get_color(i));
		value=strprintf("%f %f %f %f",c.get_r(),c.get_g(),c.get_b(),c.get_a());
		return true;
	}

	virtual bool set_value(const synfig::String& key,const synfig::String& value) override
	{
		int i(atoi(key.c_str()));
		if(i<0)
			return false;
		if(i>=dialog_palette->size())
			dialog_palette->palette_.resize(i+1);
		float r,g,b,a;
		if(!strscanf(value,"%f %f %f %f",&r,&g,&b,&a))
			return false;
		dialog_palette->set_color(Color(r,g,b,a),i);
		return true;
	}

	virtual KeyList get_key_list()const override
	{
		synfigapp::Settings::KeyList ret(synfigapp::Settings::get_key_list());

		int i;
		for(i=0;i<dialog_palette->size();i++)
			ret.push_back(strprintf("%03d",i));
		return ret;
	}
};
*/
/* === P R O C E D U R E S ================================================= */

/* === M E T H O D S ======================================================= */

Dock_PalEdit::Dock_PalEdit():
	Dockable("pal_edit",_("Palette Editor"),"palette_icon"),
	//palette_settings(new PaletteSettings(this,"colors")),
	table(2,2,false)
{
	if (instance) {
		synfig::warning("Dock_PalEdit: only one instance should exist.");
		return;
	}
	instance = this;
	
	// Make Palette Editor toolbar buttons small for space efficiency
	get_style_context()->add_class("synfigstudio-efficient-workspace");

	action_group=Gtk::ActionGroup::create("action_group_pal_edit");
	action_group->add(Gtk::Action::create_with_icon_name(
		"palette-add-color",
		"list-add",
		_("Add Color"),
		_("Add current fill color\nto the palette")
	),
		sigc::mem_fun(
			*this,
			&Dock_PalEdit::on_add_pressed
		)
	);
	action_group->add(Gtk::Action::create_with_icon_name(
		"palette-add-from-clipboard",
		"hex_icon",
		_("Add clipboard color"),
		_("Add hex color from clipboard")
	),
		sigc::mem_fun(
			*this,
			&Dock_PalEdit::add_from_clipboard
		)
	);
	action_group->add(Gtk::Action::create_with_icon_name(
		"palette-save",
		"document-save",
		_("Save palette"),
		_("Save the current palette")
	),
		sigc::mem_fun(
			*this,
			&Dock_PalEdit::on_save_pressed
		)
	);
	action_group->add(Gtk::Action::create_with_icon_name(
		"palette-load",
		"document-open",
		_("Open a palette"),
		_("Open a saved palette")
	),
		sigc::mem_fun(
			*this,
			&Dock_PalEdit::on_open_pressed
		)
	);
	action_group->add(Gtk::Action::create_with_icon_name(
		"palette-set-default",
		"view-refresh",
		_("Load default"),
		_("Load default palette")
	),
		sigc::mem_fun(
			*this,
			&Dock_PalEdit::load_default_palette
		)
	);
	action_group->add(Gtk::Action::create_with_icon_name(
			"palette-save-as-default",
			"document-save-as",
			_("Set as default"),
			_("Save current palette as the default palette")
		),
		sigc::mem_fun(
			*this,
			&Dock_PalEdit::on_set_as_default_pressed
		)
	);


	App::ui_manager()->insert_action_group(action_group);

    Glib::ustring ui_info =
	"<ui>"
	"	<toolbar action='toolbar-palette'>"
	"	<toolitem action='palette-add-color' />"
	"	<toolitem action='palette-add-from-clipboard' />"
	"	<toolitem action='palette-save' />"
	"	<toolitem action='palette-load' />"
	"	<toolitem action='palette-set-default' />"
	"	<toolitem action='palette-save-as-default' />"
	"	</toolbar>"
	"</ui>"
	;

	App::ui_manager()->add_ui_from_string(ui_info);

	if (Gtk::Toolbar* toolbar = dynamic_cast<Gtk::Toolbar*>(App::ui_manager()->get_widget("/toolbar-palette"))) {
		set_toolbar(*toolbar);
	}

	/*
	add_button(
		"list-add",
		_("Add current outline color\nto the palette")
	)->signal_clicked().connect(
		sigc::mem_fun(
			*this,
			&Dock_PalEdit::on_add_pressed
		)
	);
	*/

	add(table);
	table.set_homogeneous(true);

	load_default_palette();

	show_all_children();
}

Dock_PalEdit::~Dock_PalEdit()
{
	instance = nullptr;
	//delete palette_settings;

}

void
Dock_PalEdit::set_palette(const synfig::Palette& x)
{
	palette_=x;
	refresh();
}

void
Dock_PalEdit::on_add_pressed()
{
	add_color(synfigapp::Main::get_fill_color());
}

void
Dock_PalEdit::on_save_pressed()
{
	// it would be nice to have initial spal file name same as current canvas name, 
	// use "My Palette" as temporary spal file name as a hack.
	//synfig::String filename = selected_instance->get_file_name();
	synfig::filesystem::Path filename("My Palette");
	while (App::dialog_save_file_spal(_("Please choose a file name"), filename, ANIMATION_DIR_PREFERENCE))
	{
		// If the filename still has wildcards, then we should
		// continue looking for the file we want
		if (filename.filename().u8string().find('*') != std::string::npos) {
			continue;
		}

		{
#if _WIN32
			struct _stat s;
			int stat_return = _wstat(filename.c_str(), &s);
#else
			struct stat s;
			int stat_return = stat(filename.c_str(), &s);
#endif

			// if stat() fails with something other than 'file doesn't exist', there's been a real
			// error of some kind.  let's give up now and ask for a new path.
			if (stat_return == -1 && errno != ENOENT)
			{
				perror(filename.u8_str());
				std::string msg(synfig::strprintf(_("Unable to check whether '%s' exists."), filename.c_str()));
				App::dialog_message_1b("ERROR", msg, "details", _("Close"));
				continue;
			}

			// if the file exists and the user doesn't want to overwrite it, keep prompting for a filename
			std::string message = synfig::strprintf(_("A file named \"%s\" already exists. "
							"Do you want to replace it?"),
							filename.filename().u8_str());

			std::string details = synfig::strprintf(_("The file already exists in \"%s\". "
							"Replacing it will overwrite its contents."),
							filename.parent_path().filename().u8_str());

			if ((stat_return == 0) && !App::dialog_message_2b(
				message,
				details,
				Gtk::MESSAGE_QUESTION,
				_("Use Another Name…"),
				_("Replace"))
			)
				continue;
		}
		try {
			palette_.save_to_file(filename);
		} catch (const std::string& err) {
			synfig::error(err);
			App::dialog_message_1b("ERROR", err, "details", _("Close"));
		}
		return;
	}
}

void
Dock_PalEdit::on_open_pressed()
{
	synfig::filesystem::Path filename("*.spal");
	while(App::dialog_open_file_spal(_("Please select a palette file"), filename, ANIMATION_DIR_PREFERENCE))
	{
		// If the filename still has wildcards, then we should
		// continue looking for the file we want
		if (filename.u8string().find('*') != std::string::npos) {
			continue;
		}

		try	{
			palette_=synfig::Palette::load_from_file(filename);
		} catch (const std::string& err) {
			App::get_ui_interface()->error(err);
			break;
		} catch (...) {
			App::get_ui_interface()->error(std::string(_("Unable to open file")) + " " + _("Unknown error"));
			break;
		}
		break;
	}
	refresh();
}

void
Dock_PalEdit::on_set_as_default_pressed()
{
	synfig::filesystem::Path filename = App::get_config_file(default_palette_filename);
	try {
		palette_.save_to_file(filename);
	} catch (const std::string& err) {
		synfig::error(err);
		App::dialog_message_1b("ERROR", err, "details", _("Close"));
	}
}

static Gtk::MenuItem*
image_menu_item(const std::string& icon_name, const Glib::ustring& label_text, bool mnemonic = false)
{
	Gtk::Image* icon = Gtk::manage(new Gtk::Image());
	icon->set_from_icon_name(icon_name, Gtk::BuiltinIconSize::ICON_SIZE_BUTTON);
	Gtk::MenuItem* item = Gtk::manage(new Gtk::ImageMenuItem(*icon, label_text, mnemonic));
	item->show_all();
	return item;
}

void
Dock_PalEdit::show_menu(int i)
{
	Gtk::Menu* menu(manage(new Gtk::Menu()));
	menu->attach_to_widget(*this);

	menu->signal_hide().connect(sigc::bind(sigc::ptr_fun(&delete_widget), menu));

	Gtk::MenuItem *item = image_menu_item("type_color_icon", _("_Color"), true);
	item->signal_activate().connect(
		sigc::bind(
			sigc::mem_fun(*this,&studio::Dock_PalEdit::edit_color),
			i ));
	menu->append(*item);

	item = image_menu_item("hex_icon", _("Copy hex color code"));
	item->signal_activate().connect(
		sigc::bind(
			sigc::mem_fun(*this,&studio::Dock_PalEdit::copy_color),
			i ));
	item->show_all();
	menu->append(*item);

	item = image_menu_item("edit-delete", _("_Delete"), true);
	item->signal_activate().connect(
		sigc::bind(
			sigc::mem_fun(*this,&studio::Dock_PalEdit::erase_color),
			i ));
	menu->append(*item);

	item = image_menu_item("type_color_icon", _("Apply to selected layer"), true);
	item->signal_activate().connect(
		sigc::bind(
			sigc::mem_fun(*this, &studio::Dock_PalEdit::apply_color_to_selected_layer),
			i ));
	menu->append(*item);

	item = Gtk::manage(new Gtk::MenuItem(_("Rename"), true));
	item->signal_activate().connect(
		sigc::bind(
			sigc::mem_fun(*this, &studio::Dock_PalEdit::rename_color),
			i ));
	item->show_all();
	menu->append(*item);

#if GTK_CHECK_VERSION(3, 22, 0)
	menu->popup_at_pointer(nullptr);
#else
	menu->popup(3, gtk_get_current_event_time());
#endif
}

int
Dock_PalEdit::add_color(const synfig::Color& x)
{
	// Check for duplicate color addition to trigger confirmation dialog
	if (palette_.is_color_present(x) && !confirm_duplicate_color_addition())
		return -1;

	palette_.push_back(x);
	signal_changed()();
	refresh();
	return size()-1;
}

bool
Dock_PalEdit::check_hex_format(const std::string& hexcolor)
{
	const int strsize = hexcolor.size();

	// Check size is correct for the format: #ffffff or #fff or #f
	// these are the sizes supported by Color::set_hex()
	if (strsize != 7 && strsize != 4 && strsize != 2)
		return false;

	// Check if first character is a # for the correct format
	if (hexcolor[0] != '#')
		return false;

	// Checking if all characters are between 0-F uppercase or lowercase in ascii
	for (int i=1; i < strsize; ++i)
		if (!std::isxdigit(hexcolor[i]))
			return false;

	return true;
}

void
Dock_PalEdit::add_from_clipboard()
{
	Glib::RefPtr<Gtk::Clipboard> refClipboard = Gtk::Clipboard::get();
	std::string hexcolor = refClipboard->wait_for_text();

	// Clipboard is in hexformat. Add the color.
	if (check_hex_format(hexcolor)) {
		hexcolor = hexcolor.substr(1, 6);
		
		synfig::Color col;
		col.set_hex(hexcolor);
		col.set_a(1.0f);

		// Check for duplicate color addition to trigger confirmation dialog
		if (palette_.is_color_present(col) && !confirm_duplicate_color_addition())
			return;

		palette_.push_back(col);
		signal_changed()();
		refresh();
	}
}

void
Dock_PalEdit::copy_color(int i)
{
	if (i < 0 || i >= palette_.size()) {
		synfig::error(_("Trying to get hex code from an invalid index for the palette: %i"), i);
		return;
	}
	// Taking first 7 characters of the color string as they contain the formatted #hexadecimal color
	Glib::RefPtr<Gtk::Clipboard> refClipboard = Gtk::Clipboard::get();
	refClipboard->set_text(palette_[i].color.get_string().substr(0, 7));
}

void
Dock_PalEdit::set_color(synfig::Color x, int i)
{
	// Check for duplicate color addition to trigger confirmation dialog
	if (palette_.is_color_present(x) && !confirm_duplicate_color_addition())
		return;

	palette_[i].color=x;
	signal_changed()();
	refresh();
}

Color
Dock_PalEdit::get_color(int i)const
{
	return palette_[i].color;
}

void
Dock_PalEdit::erase_color(int i)
{
	palette_.erase(palette_.begin()+i);
	signal_changed()();
	refresh();
}

void
Dock_PalEdit::refresh()
{
	const int width(12);

	// Free table children from memory
	std::vector<Widget*> children = table.get_children();
	for(Widget* child : children)
		delete child;

	// Clear the table
	table.foreach(sigc::mem_fun(table,&Gtk::Table::remove));

	for(int i=0;i<size();i++)
	{
		Widget_Color* widget_color(manage(new Widget_Color()));
		widget_color->set_value(get_color(i));
		widget_color->set_size_request(12,12);
		if (!palette_[i].name.empty())
			widget_color->set_tooltip_text(strprintf(_("%s"), palette_[i].name.c_str()));
		widget_color->signal_activate().connect(
			sigc::bind(
				sigc::mem_fun(*this,&studio::Dock_PalEdit::select_fill_color),
				i
			)
		);
		widget_color->signal_middle_click().connect(
			sigc::bind(
				sigc::mem_fun(*this,&studio::Dock_PalEdit::select_outline_color),
				i
			)
		);
		widget_color->signal_right_click().connect(
			sigc::bind(
				sigc::mem_fun(*this,&studio::Dock_PalEdit::show_menu),
				i
			)
		);
		int c(i%width),r(i/width);
		table.attach(*widget_color, c, c+1, r, r+1, Gtk::EXPAND|Gtk::FILL, Gtk::EXPAND|Gtk::FILL, 0, 0);
	}
	table.show_all();
	queue_draw();
}


void
Dock_PalEdit::edit_color(int i)
{
	App::dialog_color->reset();
	App::dialog_color->set_color(get_color(i));
	App::dialog_color->signal_edited().connect(
		sigc::bind(
			sigc::mem_fun(*this,&studio::Dock_PalEdit::set_color),
			i
		)
	);
	App::dialog_color->present();
}

void
Dock_PalEdit::rename_color(int i)
{
	String new_name = palette_[i].name;
	while (open_dialog_rename_color(i, new_name))
	{
		new_name = trim(new_name);

		// Check if name already exists
		if (new_name.empty() || !palette_.is_color_present(new_name)) {
			palette_[i].name = new_name;
			refresh();
			return;
		}

		App::dialog_message_1b("ERROR",
							   _("Color name already exists"),
							   strprintf(_("The color name '%s' already exists in this palette.\n"
										   "Please choose another name."),
										 new_name.c_str()),
							   _("OK"));
	}
}

void
Dock_PalEdit::select_fill_color(int i)
{
	synfigapp::Main::set_fill_color(get_color(i));
}

void
Dock_PalEdit::select_outline_color(int i)
{
	synfigapp::Main::set_outline_color(get_color(i));
}

void
Dock_PalEdit::apply_color_to_selected_layer(int i) const
{
	Color color = get_color(i);

	CanvasView::Handle canvas_view = App::get_selected_canvas_view();
	if (!canvas_view)
		return;
	etl::handle<Instance> instance = canvas_view->get_instance();
	if (!instance)
		return;

	// Get ALL selected layers
	synfigapp::SelectionManager::LayerList layers = canvas_view->get_selection_manager()->get_selected_layers();
	if (layers.empty())
		return;

	synfigapp::Action::PassiveGrouper group(instance.get(), _("Apply palette color"));

	for (const synfig::Layer::Handle& layer : layers) {
		if (!layer)
			continue;

		synfig::ValueBase color_param = layer->get_param("color");
		if (color_param.get_type() == type_nil)
			continue;

		synfig::Canvas::Handle canvas = layer->get_canvas();
		synfigapp::Action::Handle action = synfigapp::Action::create("LayerParamSet");
		if (!action)
			continue;

		action->set_param("canvas", canvas);
		action->set_param("canvas_interface", canvas_view->canvas_interface());
		action->set_param("layer", layer);
		action->set_param("param", std::string("color"));
		action->set_param("new_value", synfig::ValueBase(color));

		if (!action->is_ready())
			continue;

		instance->perform_action(action);
	}
}

void
Dock_PalEdit::load_default_palette()
{
	synfig::filesystem::Path custom_path = App::get_config_file(default_palette_filename);
	try {
		palette_ = synfig::Palette::load_from_file(custom_path);
		refresh();
		return;
	} catch (...) {
		// If loading fails (e.g. file does not exist), fall back to the hardcoded palette below
	}

	int width=12;

	palette_.clear();

	// Greys
	palette_.push_back(Color::alpha());
	for(int i=0;i<width-1;i++)
	{
		Color c(
			float(i)/(float)(width-2),
			float(i)/(float)(width-2),
			float(i)/(float)(width-2)
		);
		palette_.push_back(c);
	}

	// Tans
	for(int i=0;i<width;i++)
	{
		float x(float(i)/(float)(width-1));
		const Color tan1(0.2,0.05,0);
		const Color tan2(0.85,0.64,0.20);

		palette_.push_back(Color::blend(tan2,tan1,x));
	}

	// Solids
	palette_.push_back(Color::red());
	palette_.push_back(Color(1.0f,0.25f,0.0f));	// Orange
	palette_.push_back(Color::yellow());
	palette_.push_back(Color(0.25f,1.00f,0.0f));	// yellow-green
	palette_.push_back(Color::green());
	palette_.push_back(Color(0.0f,1.00f,0.25f));	// green-blue
	palette_.push_back(Color::cyan());
	palette_.push_back(Color(0.0f,0.25f,1.0f));	// Sea Blue
	palette_.push_back(Color::blue());
	palette_.push_back(Color(0.25f,0.0f,1.0f));
	palette_.push_back(Color::magenta());
	palette_.push_back(Color(1.0f,0.0f,0.25f));


	const int levels(3);

	// Colors
	for(int j=0;j<levels;j++)
	for(int i=0;i<width;i++)
	{
		Color c(Color::red());
		c.set_hue(c.get_hue()-Angle::rot(float(i)/(float)(width)));
		c=c.clamped();
		float s(float(levels-j)/float(levels));
		s*=s;
		c.set_r(c.get_r()*s);
		c.set_g(c.get_g()*s);
		c.set_b(c.get_b()*s);
		palette_.push_back(c);
	}


	/*
	const int levels(3);

	for(int i=0;i<levels*levels*levels;i++)
	{
		Color c(
			float(i%levels)/(float)(levels-1),
			float(i/levels%levels)/(float)(levels-1),
			float(i/(levels*levels))/(float)(levels-1)
		);
		palette_.push_back(c);
	}
	*/
	refresh();
}

void
Dock_PalEdit::restore_default_palette()
{
	synfig::filesystem::Path custom_path = App::get_config_file(default_palette_filename);
	synfig::filesystem::Path backup_path = custom_path;
	backup_path.concat(".bak");

	int suffix = 1;
	while (synfig::FileSystemNative::instance()->is_file(backup_path.u8string())) {
		backup_path = custom_path;
		backup_path.concat(".bak" + std::to_string(suffix));
		suffix++;
	}

	synfig::FileSystemNative::instance()->file_rename(custom_path.u8string(), backup_path.u8string());

	load_default_palette();
}

int
Dock_PalEdit::size()const
{
	return palette_.size();
}

bool
Dock_PalEdit::confirm_duplicate_color_addition() const
{
	return App::get_ui_interface()->confirmation(
			_("The color already exists in the palette."),
			_("Do you want to add the color again"),
			_("Add"),
			_("Cancel")
		) == synfigapp::UIInterface::RESPONSE_OK;
}

bool
Dock_PalEdit::open_dialog_rename_color(int i, String& new_name)
{
	const synfig::Color& color = palette_[i].color;
	const synfig::String& current_name = palette_[i].name;

	Gtk::MessageDialog dialog(
		*App::main_window,
		_("Set Palette Color Name"),
		false,
		Gtk::MESSAGE_QUESTION,
		Gtk::BUTTONS_NONE,
		true
		);

	Gtk::Grid* grid = manage (new Gtk::Grid());
	dialog.get_content_area()->pack_start(*grid);
	dialog.add_button(_("Cancel"), Gtk::RESPONSE_CANCEL);
	Gtk::Button* rename_button = dialog.add_button(_("Rename"), Gtk::RESPONSE_OK);

	dialog.set_default_response(Gtk::RESPONSE_OK);


	const int DIALOG_ENTRY_MARGIN = 18;
	const int GRID_COL_SPACING = 6;

	Gtk::Label* label = manage (new Gtk::Label(_("New color name")));
	// label->set_margin_start(DIALOG_ENTRY_MARGIN);

	Gtk::Label* error_label = manage (new Gtk::Label());
	error_label->get_style_context()->add_class("error");
	error_label->set_line_wrap_mode(Pango::WRAP_WORD);
	error_label->set_line_wrap();

	Gtk::Entry* entry = manage(new Gtk::Entry());
	entry->set_text(current_name);
	std::string tooltip;
	if (current_name.empty())
		tooltip = _("This color is currently unnamed");
	else
		tooltip = strprintf(_("Current color name: %s"), current_name.c_str());
	entry->set_tooltip_text(tooltip);
	entry->set_placeholder_text(current_name);
	// entry->set_margin_end(DIALOG_ENTRY_MARGIN);
	entry->set_activates_default(true);
	entry->set_hexpand(TRUE);
	entry->set_halign(Gtk::ALIGN_FILL);

	Widget_Color* widget_color = Gtk::manage(new Widget_Color());
	widget_color->set_value(color);
	widget_color->set_size_request(18, -1);

	grid->set_margin_start(DIALOG_ENTRY_MARGIN);
	grid->set_margin_end(DIALOG_ENTRY_MARGIN);
	grid->set_column_spacing(6);
	grid->attach(*widget_color, 0, 0, 1, 1);
	grid->attach(*label, 1, 0, 1, 1);
	grid->attach(*entry, 2, 0, 1, 1);
	grid->attach(*error_label, 0, 1, 3, 1);

	grid->show_all();

	std::function<void()> validate_entry = sigc::track_obj([&]() {
		const String proposed_name = synfig::trim(entry->get_text());
		bool enable_ok = true;
		String error_text;

		if (proposed_name == current_name) {
			enable_ok = false;
		} else if (!proposed_name.empty() && palette_.is_color_present(proposed_name)) {
			enable_ok = false;
			error_text = _("Color name already exists.");
		}
		rename_button->set_sensitive(enable_ok);
		error_label->set_text(error_text);
	}, dialog);

	entry->signal_changed().connect(validate_entry);
	entry->signal_activate().connect(sigc::bind(sigc::mem_fun(dialog, &Gtk::Dialog::response), Gtk::RESPONSE_OK));

	validate_entry();

	dialog.show();

	if (dialog.run() != Gtk::RESPONSE_OK)
		return false;

	new_name = entry->get_text();

	return true;
}
