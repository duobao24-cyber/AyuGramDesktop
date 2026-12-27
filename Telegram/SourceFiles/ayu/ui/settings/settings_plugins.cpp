// This is the source code of AyuGram for Desktop.
//
// Copyright @Radolyn, 2026
#include "ayu/ui/settings/settings_plugins.h"

#include "ayu/plugins/plugin_manager.h"
#include "lang_auto.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "ui/toast/toast.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"

#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

namespace Settings {

using namespace Builder;

namespace {

void ShowAddPluginBox(
		not_null<Window::SessionController*> controller,
		Fn<void()> onAdded) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(u"Добавить плагин"_q));

		const auto name = box->addRow(
			object_ptr<Ui::InputField>(
				box,
				st::defaultInputField,
				rpl::single(u"Название плагина"_q)),
			st::boxRowPadding);

		const auto desc = box->addRow(
			object_ptr<Ui::InputField>(
				box,
				st::defaultInputField,
				rpl::single(u"Описание (необязательно)"_q)),
			st::boxRowPadding);

		const auto code = box->addRow(
			object_ptr<Ui::InputField>(
				box,
				st::defaultInputField,
				Ui::InputField::Mode::MultiLine,
				rpl::single(u"Код плагина (например: toast(\"Привет!\"))"_q)),
			st::boxRowPadding);

		box->addButton(rpl::single(u"Сохранить"_q), [=] {
			const auto pluginName = name->getLastText().trimmed();
			if (pluginName.isEmpty()) {
				name->showError();
				return;
			}
			AyuPlugins::PluginManager::Instance().addPlugin(
				pluginName,
				desc->getLastText(),
				code->getLastText());
			box->closeBox();
			if (onAdded) {
				onAdded();
			}
		});
		box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
	}));
}

} // namespace

AyuPluginsSection::AyuPluginsSection(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> AyuPluginsSection::title() {
	return rpl::single(u"Плагины"_q);
}

void AyuPluginsSection::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);

	AyuPlugins::PluginManager::Instance().setToastCallback([=](const QString &msg) {
		controller()->showToast(msg);
	});

	AddSubsectionTitle(content, rpl::single(u"Управление плагинами"_q));

	AddButtonWithIcon(
		content,
		rpl::single(u"Добавить плагин"_q),
		st::settingsButton,
		{ &st::menuIconAdd }
	)->addClickHandler([=] {
		ShowAddPluginBox(controller(), [=] {
			controller()->showToast(u"Плагин добавлен! Переоткройте раздел для обновления списка."_q);
		});
	});

	AddButtonWithIcon(
		content,
		rpl::single(u"Запустить активные плагины (Тест)"_q),
		st::settingsButton,
		{ &st::menuIconPlay }
	)->addClickHandler([=] {
		AyuPlugins::PluginManager::Instance().runHook(u"onTest"_q);
	});

	AddSkip(content);
	AddDivider(content);
	AddSkip(content);
	AddSubsectionTitle(content, rpl::single(u"Установленные плагины"_q));

	const auto &plugins = AyuPlugins::PluginManager::Instance().plugins();
	if (plugins.isEmpty()) {
		AddSkip(content);
		AddSubsectionTitle(content, rpl::single(u"Пока нет установленных плагинов"_q));
	} else {
		for (const auto &plugin : plugins) {
			const auto id = plugin.id;
			const auto button = AddButtonWithIcon(
				content,
				rpl::single(plugin.name),
				st::settingsButton,
				{ &st::menuIconCustomize }
			);
			button->toggleOn(rpl::single(plugin.enabled));
			button->toggledChanges(
			) | rpl::on_next([=](bool enabled) {
				AyuPlugins::PluginManager::Instance().setEnabled(id, enabled);
			}, button->lifetime());
		}
	}

	Ui::ResizeFitChild(this, content);
}

Type AyuPluginsId() {
	return AyuPluginsSection::Id();
}

} // namespace Settings
