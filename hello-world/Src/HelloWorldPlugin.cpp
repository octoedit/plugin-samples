// Copyright (c) 2026 Krzysztof Hawrylewicz
// SPDX-License-Identifier: MIT
// Part of the OctoEdit sample plugins (https://octoedit.com).

// HelloWorldPlugin.cpp
//
// Reference plugin. Demonstrates the minimal shape of an OctoEdit plugin:
//   - one IPlugin implementation,
//   - one IPluginFactory derived from QObject for the Qt loader,
//   - a plugin.json next to the binary.
//
// Built via mte_add_plugin() (see CMakeLists.txt in this folder). The
// resulting module lands in <build>/Plugins/ with plugin.json embedded in
// it; copy it into the editor's Plugins folder and restart the editor.

#include <PluginApi/AppSettingsKeys.h>
#include <PluginApi/ICommandRegistry.h>
#include <PluginApi/IEditorService.h>
#include <PluginApi/IEventBus.h>
#include <PluginApi/ILogger.h>
#include <PluginApi/IMenuRegistry.h>
#include <PluginApi/IPlugin.h>
#include <PluginApi/IPluginContext.h>
#include <PluginApi/ISettings.h>
#include <PluginApi/PluginEvents.h>
#include <PluginApi/PluginMacros.h>
#include <PluginApi/Qt/ISettingsPage.h>
#include <PluginApi/Qt/PluginQtGlue.h>

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QCoreApplication>
#include <QEvent>
#include <QObject>
#include <QPointer>
#include <QWidget>

#include <memory>
#include <string>

namespace
{

    class HelloWorldPlugin;

    // Translation context shared with the .ts catalogs under
    // Translations/.
    constexpr const char* kTrContext = "HelloWorldPlugin";

    inline QString tr_(const char* source)
    {
        return QCoreApplication::translate(kTrContext, source);
    }

    // Simple settings page demonstrating ISettingsRegistry. The widget
    // edits a single "greeting" string read/written through the
    // ISettings handed to the plugin in initialize().
    class HelloWorldSettingsPage final : public MTE::plugin::ISettingsPage
    {
    public:
        explicit HelloWorldSettingsPage(MTE::plugin::ISettings& settings)
            : m_settings(settings)
        {
        }

        std::string category() const override { return "Plugins/Hello World"; }
        std::string title() const override    { return "Hello World"; }
        std::string scope() const override    { return "plugins/org.mte.helloworld"; }

        QWidget* createWidget(QWidget* parent) override
        {
            auto* w = new QWidget(parent);
            auto* form = new QFormLayout(w);
            m_edit = new QLineEdit(w);
            m_edit->setText(QString::fromStdString(
                m_settings.getString("greeting", "Hi!")));
            form->addRow(tr_("Greeting:"), m_edit.data());

            // React to live language changes broadcast by the host's
            // TranslationManager after the user changes the language in
            // Preferences. We just refresh the row label.
            class Filter final : public QObject
            {
            public:
                Filter(QObject* parent, QFormLayout* form, QWidget* field)
                    : QObject(parent), m_form(form), m_field(field) {}
            protected:
                bool eventFilter(QObject*, QEvent* ev) override
                {
                    if (ev && ev->type() == QEvent::LanguageChange && m_form)
                    {
                        if (auto* label = qobject_cast<QLabel*>(
                                m_form->labelForField(m_field)))
                        {
                            label->setText(tr_("Greeting:"));
                        }
                    }
                    return false;
                }
            private:
                QFormLayout* m_form;
                QWidget*     m_field;
            };
            w->installEventFilter(new Filter(w, form, m_edit.data()));
            return w;
        }

        void apply() override
        {
            if (m_edit)
            {
                m_settings.setString(
                    "greeting", m_edit->text().toStdString());
                m_settings.sync();
            }
        }

        void reset() override
        {
            if (m_edit)
            {
                m_edit->setText(QString::fromStdString(
                    m_settings.getString("greeting", "Hi!")));
            }
        }

    private:
        MTE::plugin::ISettings& m_settings;
        QPointer<QLineEdit>     m_edit;
    };

    class HelloWorldPlugin final : public MTE::plugin::IPlugin
    {
    public:
        MTE::plugin::PluginInfo info() const override
        {
            MTE::plugin::PluginInfo i;
            i.id          = "org.mte.helloworld";
            i.name        = "Hello World";
            i.version     = "1.0.1";
            i.vendor      = "OctoEdit";
            i.description = "Minimal sample plugin demonstrating the plugin API.";
            i.apiVersion  = MTE::plugin::MTE_PLUGIN_API_VERSION;
            return i;
        }

        bool initialize(MTE::plugin::IPluginContext& ctx) override
        {
            m_editor      = &ctx.editor();
            m_logger      = &ctx.log();
            m_settings    = &ctx.settings();
            m_appSettings = &ctx.appSettings();

            // "Ctrl+Alt+H" → ⌥⌘H on macOS, the system's Hide Others; bind
            // ⌃⌥H there instead (portable "Meta" = ⌃ on macOS).
            m_command = ctx.commands().registerCommand(
                {"helloworld.sayHi", "Say Hi", "Ctrl+Alt+H", "Hello",
                 /*scope*/ "",
                 { { std::string(MTE::plugin::platform_id::kMacOS),
                     "Meta+Alt+H" } }},
                [this] { onSayHi(); });

            m_menu = ctx.menus().addItem("Plugins/Hello/Say Hi",
                                         "helloworld.sayHi");

            m_settingsPage = ctx.settingsRegistry().registerPage(
                std::make_unique<HelloWorldSettingsPage>(*m_settings));

            m_activeChanged = ctx.events().subscribe<
                MTE::plugin::events::ActiveDocumentChanged>(
                [this](const MTE::plugin::events::ActiveDocumentChanged& e) {
                    if (m_logger != nullptr)
                    {
                        m_logger->debug(
                            "HelloWorld: active document changed to "
                            + std::to_string(e.doc));
                    }
                });

            m_settingsChanged = ctx.events().subscribe<
                MTE::plugin::events::SettingsChanged>(
                [this](const MTE::plugin::events::SettingsChanged& e) {
                    // React on app-wide changes (empty scope) and on our
                    // own plugin's bucket.
                    if (!e.scope.empty()
                        && e.scope != "plugins/org.mte.helloworld")
                    {
                        return;
                    }
                    if (m_logger == nullptr) { return; }
                    if (m_settings != nullptr)
                    {
                        m_logger->info(
                            "HelloWorld: greeting is now '"
                            + m_settings->getString("greeting", "Hi!") + "'.");
                    }
                    if (e.scope.empty() && m_appSettings != nullptr)
                    {
                        const auto theme = m_appSettings->getString(
                            std::string(MTE::plugin::app_settings::UiTheme),
                            MTE::plugin::app_settings::DefaultUiTheme);
                        m_logger->info(
                            "HelloWorld: app theme is now '" + theme + "'.");
                    }
                });

            if (m_logger != nullptr)
            {
                m_logger->info("HelloWorld plugin initialised.");
            }
            return true;
        }

        void shutdown() noexcept override
        {
            m_activeChanged.reset();
            m_settingsChanged.reset();
            m_settingsPage.reset();
            m_menu.reset();
            m_command.reset();
            m_editor      = nullptr;
            m_logger      = nullptr;
            m_settings    = nullptr;
            m_appSettings = nullptr;
        }

    private:
        void onSayHi()
        {
            if (m_editor == nullptr)
            {
                return;
            }
            const auto doc = m_editor->activeDocument();
            if (doc == 0)
            {
                return;
            }
            const std::string greeting = m_settings != nullptr
                ? m_settings->getString("greeting", "Hi!")
                : std::string("Hi!");
            m_editor->replaceSelection(doc, greeting);
        }

        MTE::plugin::IEditorService*  m_editor      = nullptr;
        MTE::plugin::ILogger*         m_logger      = nullptr;
        MTE::plugin::ISettings*       m_settings    = nullptr;
        const MTE::plugin::ISettings* m_appSettings = nullptr;
        MTE::plugin::CommandToken     m_command;
        MTE::plugin::MenuToken        m_menu;
        MTE::plugin::SettingsPageToken m_settingsPage;
        MTE::plugin::Subscription     m_activeChanged;
        MTE::plugin::Subscription     m_settingsChanged;
    };

} // namespace

class HelloWorldFactory final : public QObject,
                                public MTE::plugin::IPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID MTE_PLUGIN_FACTORY_IID FILE "plugin.json")
    Q_INTERFACES(MTE::plugin::IPluginFactory)

public:
    std::unique_ptr<MTE::plugin::IPlugin> create() override
    {
        return std::make_unique<HelloWorldPlugin>();
    }
};

#include "HelloWorldPlugin.moc"
