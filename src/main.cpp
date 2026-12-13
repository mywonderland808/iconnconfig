#include "iconnconfigmain.h"
#ifdef ICONNCONFIG_SCREENSHOTS
#include "debug/screenshottools.h"
#include <QTimer>
#endif

#include <QApplication>
#include <QCommandLineParser>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

int main(int argc, char *argv[]) {
	QApplication app(argc, argv);
	QCoreApplication::setOrganizationName("punkt-k");
	QCoreApplication::setOrganizationDomain("www.punkt-k.de");
	QCoreApplication::setApplicationName("iConnConfig");
	QCoreApplication::setApplicationVersion("0.4");

	QTranslator mioConfigTranslator;
	QTranslator qtTranslator;
	QLocale::setDefault(QLocale("en_EN"));

	if (mioConfigTranslator.load(QLocale(), QLatin1String("iconnconfig"),
								 QLatin1String("_"),
								 QLatin1String(":/translations/tr"))) {
		app.installTranslator(&mioConfigTranslator);

		qtTranslator.load(
			QLocale(), QLatin1String("qt"), QLatin1String("_"),
			QLibraryInfo::path(QLibraryInfo::TranslationsPath));
		app.installTranslator(&qtTranslator);
	}

	QCommandLineParser *parser = new QCommandLineParser();
	parser->setApplicationDescription("Mio Config");
	parser->addHelpOption();
	parser->addVersionOption();

	// A boolean option with multiple names (-f, --filename)
	QCommandLineOption filenameOption(
		QStringList() << "f"
					  << "filename",
		QCoreApplication::translate("main", "filename to read settings from."),
		"filename");
	parser->addOption(filenameOption);
	QCommandLineOption exportOption(
		QStringList() << "export",
		QCoreApplication::translate("main",
									"with -f: export device settings to the file instead of importing"));
	parser->addOption(exportOption);
#ifdef ICONNCONFIG_SCREENSHOTS
	QCommandLineOption screenshotsOption(
		QStringLiteral("screenshots"),
		QCoreApplication::translate(
			"main", "developer build: render all pages into a directory"),
		QStringLiteral("directory"));
	parser->addOption(screenshotsOption);
#endif

	// Process the actual command line arguments given by the user
	parser->process(app);
#ifdef ICONNCONFIG_SCREENSHOTS
	// MioMain takes ownership of the parser and deletes it.
	const QString screenshotsDir =
		parser->isSet(QStringLiteral("screenshots"))
			? parser->value(QStringLiteral("screenshots"))
			: QString();
#endif
	MioMain w(parser);
	w.show();
#ifdef ICONNCONFIG_SCREENSHOTS
	if (!screenshotsDir.isEmpty()) {
		QTimer::singleShot(2500, &w, [&w, screenshotsDir]() {
			w.captureScreenshots(screenshotsDir);
			qApp->quit();
		});
	}
#endif
	return app.exec();
}
