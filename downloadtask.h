#pragma once
#include <QObject>
#include <QRunnable>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <lexbor/dom/dom.h>
#include <lexbor/html/html.h>
#include <iostream>
#include <vector>
#include <string>
#include <QMap>


class DownloadTask : public QObject, public QRunnable
{
    Q_OBJECT

public:
    DownloadTask(const QByteArray& htmlData, const QString& downloadDir, QNetworkAccessManager* networkManager, QString loadedUrl, QMap<QString, int> urlToRowMap);
    std::vector<std::string> parseHtmlForImages(const std::string& htmlContent, const std::string& baseUrl);
    QString urlToFolderName(const QString& pageUrl);
    void saveImageToFile(const QString& imageUrl, const QByteArray& imageData);
    void downloadImage(const QString& imageUrlObj);
    void run() override;

signals:
    void downloadProgress(int row, int progress);  // Signal emitted to update progress
    void downloadCompleted(int row, int numImages, double sizeMb); //On completion

private slots:
    void saveImageToFile(const QString& imageUrl, const QByteArray& imageData);

private:
    QString downloadDirectory{}; // Base directory for saving images
    int row{};  // Row in the table for updating progress/status
    double sizeMb{};
    int numImages{};
    int imagesDownloaded{}; // Initialize to track progress
    int totalImages{}; //Total number of images to download
    QByteArray htmlData{};
    QNetworkAccessManager* networkManager{};
    std::string htmlContent{};
    std::string baseUrl{};
    QString base{};
    QMap<QUrl, int> urlToRowMap;
};
