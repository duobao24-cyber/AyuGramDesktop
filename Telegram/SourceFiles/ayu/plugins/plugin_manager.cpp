// This is the source code of AyuGram for Desktop.
//
// Copyright @Radolyn, 2026
#include "ayu/plugins/plugin_manager.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUuid>

namespace AyuPlugins {

PluginManager &PluginManager::Instance() {
	static PluginManager instance;
	return instance;
}

PluginManager::PluginManager() {
	load();
}

QString PluginManager::storagePath() const {
	const auto dir = QStandardPaths::writableLocation(
		QStandardPaths::AppDataLocation) + u"/ayu_plugins"_q;
	QDir().mkpath(dir);
	return dir + u"/plugins.json"_q;
}

void PluginManager::load() {
	_plugins.clear();
	QFile file(storagePath());
	if (!file.open(QIODevice::ReadOnly)) {
		return;
	}
	const auto doc = QJsonDocument::fromJson(file.readAll());
	if (!doc.isArray()) {
		return;
	}
	for (const auto &val : doc.array()) {
		const auto obj = val.toObject();
		PluginEntry entry;
		entry.id = obj[u"id"_q].toString();
		entry.name = obj[u"name"_q].toString();
		entry.description = obj[u"description"_q].toString();
		entry.code = obj[u"code"_q].toString();
		entry.enabled = obj[u"enabled"_q].toBool(true);
		if (!entry.id.isEmpty() && !entry.name.isEmpty()) {
			_plugins.push_back(std::move(entry));
		}
	}
}

void PluginManager::save() const {
	QJsonArray arr;
	for (const auto &p : _plugins) {
		QJsonObject obj;
		obj[u"id"_q] = p.id;
		obj[u"name"_q] = p.name;
		obj[u"description"_q] = p.description;
		obj[u"code"_q] = p.code;
		obj[u"enabled"_q] = p.enabled;
		arr.push_back(obj);
	}
	QFile file(storagePath());
	if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
	}
}

const QVector<PluginEntry> &PluginManager::plugins() const {
	return _plugins;
}

QString PluginManager::addPlugin(
		const QString &name,
		const QString &description,
		const QString &code) {
	PluginEntry entry;
	entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
	entry.name = name.trimmed();
	entry.description = description.trimmed();
	entry.code = code;
	entry.enabled = true;
	_plugins.push_back(entry);
	save();
	return entry.id;
}

void PluginManager::setEnabled(const QString &id, bool enabled) {
	for (auto &p : _plugins) {
		if (p.id == id) {
			p.enabled = enabled;
			save();
			return;
		}
	}
}

void PluginManager::removePlugin(const QString &id) {
	_plugins.erase(
		std::remove_if(_plugins.begin(), _plugins.end(), [&](const PluginEntry &p) {
			return p.id == id;
		}),
		_plugins.end());
	save();
}

void PluginManager::setToastCallback(std::function<void(const QString &)> cb) {
	_toastCallback = std::move(cb);
}

void PluginManager::runHook(const QString &hookName, const QString &context) {
	for (const auto &p : _plugins) {
		if (p.enabled) {
			executePluginCode(p, hookName, context);
		}
	}
}

void PluginManager::executePluginCode(
		const PluginEntry &plugin,
		const QString &hookName,
		const QString &context) {
	// Lightweight built-in action parser for MVP:
	// Supports lines like: toast("Hello!") or gift("star")
	const auto lines = plugin.code.split('\n');
	for (const auto &rawLine : lines) {
		const auto line = rawLine.trimmed();
		if (line.startsWith(u"toast("_q) && line.endsWith(u")"_q)) {
			auto msg = line.mid(6, line.length() - 7).trimmed();
			if ((msg.startsWith('"') && msg.endsWith('"'))
				|| (msg.startsWith('\'') && msg.endsWith('\''))) {
				msg = msg.mid(1, msg.length() - 2);
			}
			if (_toastCallback && !msg.isEmpty()) {
				_toastCallback(msg);
			}
		}
	}
	Q_UNUSED(hookName);
	Q_UNUSED(context);
}

} // namespace AyuPlugins
