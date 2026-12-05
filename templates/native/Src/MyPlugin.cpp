// Copyright (c) 2026 Krzysztof Hawrylewicz
// SPDX-License-Identifier: MIT

// MyPlugin.cpp
//
// Starter plugin generated from the MTE Plugin SDK template. Replace the
// id, the command/menu names, and the behaviour with whatever your
// plugin needs. See <sdk>/share/MTEPluginSDK/PLUGIN_ARCHITECTURE.md for
// the full API reference.

#include <PluginApi/ICommandRegistry.h>
#include <PluginApi/IEditorService.h>
#include <PluginApi/ILogger.h>
#include <PluginApi/IMenuRegistry.h>
#include <PluginApi/IPlugin.h>
#include <PluginApi/IPluginContext.h>
#include <PluginApi/PluginMacros.h>
#include <PluginApi/Qt/PluginQtGlue.h>

#include <QObject>

#include <memory>

namespace
{

    class MyPlugin final : public MTE::plugin::IPlugin
    {
    public:
        MTE::plugin::PluginInfo info() const override
        {
            MTE::plugin::PluginInfo i;
            i.id         = "com.example.myplugin";
            i.name       = "My Plugin";
            i.version    = "0.1.0";
            i.vendor     = "Example";
            i.apiVersion = MTE::plugin::MTE_PLUGIN_API_VERSION;
            return i;
        }

        bool initialize(MTE::plugin::IPluginContext& ctx) override
        {
            m_editor  = &ctx.editor();
            m_command = ctx.commands().registerCommand(
                {"myplugin.run", "Run My Plugin", "", "MyPlugin"},
                [this] {
                    if (m_editor != nullptr)
                    {
                        const auto doc = m_editor->activeDocument();
                        if (doc != 0)
                        {
                            m_editor->replaceSelection(doc, "Hello from MyPlugin!");
                        }
                    }
                });
            m_menu = ctx.menus().addItem("Plugins/MyPlugin/Run", "myplugin.run");
            ctx.log().info("MyPlugin initialised.");
            return true;
        }

        void shutdown() noexcept override
        {
            m_menu.reset();
            m_command.reset();
            m_editor = nullptr;
        }

    private:
        MTE::plugin::IEditorService* m_editor = nullptr;
        MTE::plugin::CommandToken    m_command;
        MTE::plugin::MenuToken       m_menu;
    };

} // namespace

class MyPluginFactory final : public QObject, public MTE::plugin::IPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID MTE_PLUGIN_FACTORY_IID FILE "plugin.json")
    Q_INTERFACES(MTE::plugin::IPluginFactory)

public:
    std::unique_ptr<MTE::plugin::IPlugin> create() override
    {
        return std::make_unique<MyPlugin>();
    }
};

#include "MyPlugin.moc"
