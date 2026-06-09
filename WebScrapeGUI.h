#pragma once

#include <QtWidgets/QMainWindow>
#include <QMainWindow> // Includes the QMainWindow class from the Qt framework
#include <QThreadPool>
#include <QQueue>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QPushButton>
#include <QMap>
#include "downloadtask.h"
#include <QNetworkAccessManager>
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineCookieStore>

#ifndef WEBSCRAPEGUI_H
#define WEBSCRAPEGUI_H


struct ImageSet {
    QString name{};             // Name for the set of images
    QString url{};              // URL to scrape
    unsigned int pages{};       // Number of images (pages) found
    double sizeMb{};            // Size in MB
    QString status{};           // Current status of the scraping task
    unsigned int progress{};    // Progress percentage
};

// WebScrapeGUI class declaration
class WebScrapeGUI : public QMainWindow
{
    Q_OBJECT //Macro necessary for all classes that use Qt's Signal-slot system

public:
    void saveSettings(); // To save the size and position
    void restoreSettings(); // To restore the size and position

public:
    explicit WebScrapeGUI(QWidget* parent = {});
    ~WebScrapeGUI();

private slots:
    void startScraping();  // Slot to handle scraping logic
    void addUrlToList();       // Slot to add URL to list
    void startNextDownload(); //
    void setDownloadDirectory(); //Slot for choosing directory
    void updateDownloadProgress(int row, int progress);
    void handleDownloadCompleted(int row, int numImages, double sizeMb);
    void onPageLoadFinished(bool ok);

private:

    //Widgets that need to be accessed across functions
    QTableWidget* downloadList{}; //Table to list downloads
    QPlainTextEdit* urlInput{}; //Input field for URL
    QPushButton* addURLButton{};   // Button to add URLs
    QPushButton* startScrapeButton{}; // Button to start scraping
    QPushButton* setDownloadDirectoryButton{};
    QWebEngineView* webEngineView{};      // Used for rendering pages
    QWebEngineProfile* webProfile{};      // Manages headers and cookies
    QWebEngineCookieStore* cookieStore{}; // Manages cookies
    QMap<QString, int> urlToRowMap{};  // Maps URLs to their table rows

    QString downloadDirectory{};
    QList<ImageSet> imageSets{};  // List to store all ImageSets
    QQueue<int> pendingUrls{};    //Queue of pending URL rows
    QThreadPool* threadPool{};    //Thread pool to limit conurrent downloads
    const int maxConcurrentDownloads{ 5 }; //Limit to 5 concurrent downloads
    QNetworkAccessManager* networkManager{};
    QNetworkReply* reply{};
    int row{};
};

#endif 
