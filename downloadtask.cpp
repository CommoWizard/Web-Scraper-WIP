#include "downloadtask.h"
#include <QNetworkRequest>
#include <QEventLoop>
#include <QFile>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <lexbor/html/html.h>
#include <lexbor/dom/dom.h>
#include <lexbor/dom/interfaces/element.h>
#include <iostream>
#include <vector>
#include <string>
#include <QMap>


DownloadTask::DownloadTask(const QByteArray& htmlData, const QString &downloadDir, QNetworkAccessManager* networkManager, QString loadedUrl, QMap<QString, int> urlToRowMap)
    : htmlData(htmlData), base(loadedUrl), row(urlToRowMap[loadedUrl]), downloadDirectory(downloadDir), networkManager(networkManager), sizeMb(0), imagesDownloaded(0), totalImages(0)
{
}

std::vector<std::string> DownloadTask::parseHtmlForImages(const std::string& htmlContent, const std::string& baseUrl) {
    std::vector<std::string> imageUrls{};

    // Create an HTML document
    lxb_html_document_t* document = lxb_html_document_create();
    if (!document) {
        std::cerr << "Failed to create Lexbor HTML document" << std::endl;
        return imageUrls;
    }

    // Parse the HTML
    lxb_status_t status = lxb_html_document_parse(document, (const lxb_char_t*)htmlContent.c_str(), htmlContent.size());
    if (status != LXB_STATUS_OK) {
        std::cerr << "Failed to parse HTML content" << std::endl;
        lxb_html_document_destroy(document);
        return imageUrls;
    }

    // Get the <body> element
    lxb_dom_element_t* body = (lxb_dom_element_t*)lxb_html_document_body_element(document);
    if (!body) {
        std::cerr << "Failed to find <body> element" << std::endl;
        lxb_html_document_destroy(document);
        return imageUrls;
    }

    // Find all <img> elements within the <body>
    lxb_dom_collection_t* collection = lxb_dom_collection_make(&document->dom_document, 128);
    if (!collection) {
        std::cerr << "Failed to create DOM collection" << std::endl;
        lxb_html_document_destroy(document);
        return imageUrls;
    }

    // Collect <img> elements
    lxb_dom_elements_by_tag_name(body, collection, (const lxb_char_t*)"img", 3);
    for (size_t i = 0; i < lxb_dom_collection_length(collection); i++) {
        lxb_dom_element_t* img = lxb_dom_collection_element(collection, i);
        if (!img) {
            continue;
        }

        // Extract the "src" attribute
        lxb_dom_attr_t* attr = lxb_dom_element_attr_by_name(img, (const lxb_char_t*)"src", 3);
        if (attr) {
            const char* src = (const char*)attr->value->data;
            if (src) {
                // Resolve relative URLs
                std::string resolvedUrl;
                if (std::string(src).find("http") == 0) {
                    resolvedUrl = src;
                }
                else {
                    resolvedUrl = baseUrl + src;  // Simplistic URL resolution
                }
                imageUrls.push_back(resolvedUrl);
            }
        }
    }
    //Test Case to ensure HTML is parsed correctly. If pass = Issue is further 
    QFile logObj("C:/Users/brand/Documents/logParse.txt");
    if (logObj.open(QIODevice::WriteOnly | QIODevice::Text)) {
        for (int index = 0; index < imageUrls.size(); index++)
        {
            QDataStream out(&logObj);
            out << QString::fromStdString(imageUrls[index]) + "\n";
        }
        logObj.close();
    }

    // Cleanup
    lxb_dom_collection_destroy(collection, true);
    lxb_html_document_destroy(document);

    return imageUrls;
}

void DownloadTask::run()
{
    htmlContent = htmlData.toStdString();
    baseUrl = base.toStdString();
    std::vector<std::string> imageUrls = parseHtmlForImages(htmlContent, baseUrl);

    
    QStringList imageUrlsObj{};
    for (const auto& url : imageUrls) {
        imageUrlsObj.append(QString::fromStdString(url));
    }
    totalImages = imageUrlsObj.size();

    for (const QString &imageUrlObj : imageUrlsObj) {
        downloadImage(imageUrlObj);
    }
   
    emit downloadCompleted(row, totalImages, sizeMb);
}


void DownloadTask::downloadImage(const QString& imageUrlObj) 
{
    QUrl imageUrl(imageUrlObj);
    QNetworkRequest imageRequest(imageUrl);
    QNetworkReply* imageReplyObj = networkManager->get(imageRequest);

    connect(imageReplyObj, &QNetworkReply::finished, this, [this, imageReplyObj, imageUrlObj]()
        {
            if (imageReplyObj->error() != QNetworkReply::NoError) {
                qWarning() << "Failed to download image:" << imageUrlObj << "Error:" << imageReplyObj->errorString();
                imageReplyObj->deleteLater();
                return;
            }

            QByteArray imageDataObj = imageReplyObj->readAll();
            saveImageToFile(imageUrlObj, imageDataObj); //Save the image

            sizeMb += imageDataObj.size() / (1024.0 * 1024.0);

            imageReplyObj->deleteLater();

            //Update progress as each image is saved
            imagesDownloaded++;
            int progress = static_cast<int>((imagesDownloaded * 100) / totalImages);
            emit downloadProgress(row, progress); //Emit signal to update GUI progress bar
        });
    }

void DownloadTask::saveImageToFile(const QString& imageUrl, const QByteArray& imageData)
{
    //Create a directory for the main URL (e.g., "images/main_url_folder")
    QString folderName = urlToFolderName(base); //Use the main page URL to generate a folder name
    QDir dirObj(downloadDirectory + "/" + folderName); //Use a directory for each image set
    if (!dirObj.exists()) dirObj.mkpath(".");

    //Extract the file name from the image URL
    QString fileName = QFileInfo(QUrl(imageUrl).path()).fileName();
    if (fileName.isEmpty()) {
        qWarning() << "Invalid file name for URL: " << imageUrl;
        return;
    }
    QFile fileObj(dirObj.filePath(fileName));

    if (fileObj.open(QIODevice::WriteOnly))
    {
        fileObj.write(imageData);
        fileObj.close();
    }
}

QString DownloadTask::urlToFolderName(const QString& pageUrl)
{
    QString folderName = pageUrl;
    folderName.replace("https://", "").replace("http://", "").replace("/", "_").replace(":", "_").replace(".com", "_");
    return folderName;
}