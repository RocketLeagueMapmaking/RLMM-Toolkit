#pragma once

#include <QtPlugin>
#include <QVariantMap>

class QWidget;

#define RLMMInterface_iid "com.rlmm.RLMMInterface/2.0"

// What plugins for RLMM Toolkit implement. This file has to be the same in the toolkit and in plugins.
//
// The toolkit goes through these steps for every plugin, always on the UI thread:
//
//   1. The plugin is created. Do nothing yet, because the toolkit may still turn it away.
//   2. manifest()    The toolkit checks the ID and the version that the plugin needs.
//   3. start()       The plugin creates the content of its tab, which the toolkit then adds.
//   4. tabOpened()   Every time that the user opens the tab.
//   5. stop()        The plugin is about to be uninstalled or reloaded, or the toolkit closes.
//   6. The plugin is deleted, and its DLL is unloaded.
class RLMMInterface {
public:
    virtual ~RLMMInterface() = default;

    // The fields of PluginManifest.hpp. A map, so that new fields do not break existing plugins.
    virtual QVariantMap manifest() const = 0;

    // Returns the content of the tab, which still belongs to the plugin. Called once.
    virtual QWidget* start() = 0;

    // A good place to look for changes that were made elsewhere, such as in the toolkit's settings
    virtual void tabOpened() {}

    // End all threads, and delete the content of the tab. Nothing of the plugin may run after this.
    virtual void stop() = 0;
};

Q_DECLARE_INTERFACE(RLMMInterface, RLMMInterface_iid)
