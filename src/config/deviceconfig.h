#ifndef DEVICECONFIG_H
#define DEVICECONFIG_H

#include "../device.h"

#include <QJsonObject>
#include <QString>

class DeviceConfig {
  public:
	// Format version written to the "format" field.
	static constexpr int FORMAT_VERSION = 1;

	// Read the complete configuration from the device into a portable
	// JSON object. Returns false and sets `error` on fatal errors.
	static bool exportToJson(Device *device, QJsonObject &out,
							 QString &error);

	// Write a previously exported configuration back to the device.
	// Returns false and sets `error` on fatal errors; individual failed
	// settings are reported in `warnings`.
	static bool importFromJson(Device *device, const QJsonObject &in,
							   QString &error, QStringList &warnings);

  private:
	DeviceConfig() = delete;
};

#endif // DEVICECONFIG_H
