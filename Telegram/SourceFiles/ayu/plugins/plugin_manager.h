// This is the source code of AyuGram for Desktop.
//
// Copyright @Radolyn, 2026
#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <functional>

namespace AyuPlugins {

struct PluginEntry {
	QString id;
	QString name;
	QString description;
	QString code;
	bool enabled = true;
};

class PluginManager final : public QObject {
public:
	static PluginManager &Instance();

	void load();
	void save() const;

	[[nodiscard]] const QVector<PluginEntry> &plugins() const;

	QString addPlugin(
		const QString &name,
		const QString &description,
		const QString &code);
	void setEnabled(const QString &id, bool enabled);
	void removePlugin(const QString &id);

	// Execute all enabled plugins for a given hook/event
	void runHook(const QString &hookName, const QString &context = {});

	// Register a C++ callback for UI/toast notifications from plugins
	void setToastCallback(std::function<void(const QString &)> cb);

private:
	PluginManager();
	QString storagePath() const;
	void executePluginCode(const PluginEntry &plugin, const QString &hookName, const QString &context);

	QVector<PluginEntry> _plugins;
	std::function<void(const QString &)> _toastCallback;
};

} // namespace AyuPlugins
