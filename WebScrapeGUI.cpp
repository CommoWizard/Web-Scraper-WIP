#include "WebScrapeGUI.h"
#include <QSettings>
#include <QMenu>
#include <QMenuBar>
#include <QtWidgets/QApplication>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QPlainTextEdit>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QGradient>
#include <QPushButton>
#include <QProgressbar>
#include <QNetworkAccessManager>

WebScrapeGUI::WebScrapeGUI(QWidget *parent) : QMainWindow(parent)
{


    QFile styleFile("Adaptic.qss");
    styleFile.open(QFile::ReadOnly);
    QString styleSheet = QLatin1String(styleFile.readAll());
    qApp->setStyleSheet(styleSheet);
    webEngineView = (new QWebEngineView(this)),
        webProfile = (QWebEngineProfile::defaultProfile()),
        cookieStore = (webProfile->cookieStore());
    {
        // Set up the web engine view
        webEngineView->setPage(new QWebEnginePage(webProfile, webEngineView));

        // Handle page load finished signal
        connect(webEngineView->page(), &QWebEnginePage::loadFinished, this, &WebScrapeGUI::onPageLoadFinished);
    }

    networkManager = new QNetworkAccessManager(this);

    this->setWindowTitle("Ultimate Web Scraper"); //sets Title
    this->resize(400, 300); //widget = 400px, height = 300px
    this->restoreSettings(); //Restore window size and position on start
    this->setWindowIcon(QIcon(":/Icons/MindGobby.png"));

    //Setting up the Menu Bar
    QMenu* fileMenu = menuBar()->addMenu("File");
    QAction* exitAction = fileMenu->addAction("Exit");
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);

    //Central Widget
    QWidget* mainWidget = new QWidget(this);
    this->setCentralWidget(mainWidget);

    //Main Vert Widget
    QVBoxLayout* vertLayout = new QVBoxLayout(mainWidget);
    vertLayout->setSpacing(6);
    vertLayout->setContentsMargins(2,7, 2, 2);

    //TabWidget setup with multiple Tabs
    QTabWidget* myTabs = new QTabWidget();
    QWidget* tab1Widget = new QWidget();
    QWidget* tab2Widget = new QWidget();
    QWidget* tab3Widget = new QWidget();
    myTabs->addTab(tab1Widget, "Downloads");
    myTabs->addTab(tab2Widget, "Options");
    myTabs->addTab(tab3Widget, "TBD");
    myTabs->setTabPosition(QTabWidget::North);
    myTabs->setTabShape(QTabWidget::Rounded);
    
    //Setting Tab Widget in main Vert 
    vertLayout->addWidget(myTabs);

    //Setting up vertical layout in tab 1
    QVBoxLayout* tab1VertLayout = new QVBoxLayout();
    tab1Widget->setLayout(tab1VertLayout);
    tab1VertLayout->setSpacing(3);
    tab1VertLayout->setContentsMargins(30, 20, 30, 20);

    QVBoxLayout* tab1VertLayout2 = new QVBoxLayout();
        tab1VertLayout2->setSpacing(3);
        tab1VertLayout2->setContentsMargins(30, 2, 30, 2);

    //Setting up TableWidget
        downloadList = new QTableWidget();

        downloadList->setMinimumSize(QSize(400, 80));
        /*downloadList->setMaximumSize(QSize(16777215, 800));
        downloadList->setAutoFillBackground(false);
        downloadList->setFrameShape(QFrame::Shape::StyledPanel);
        downloadList->setFrameShadow(QFrame::Shadow::Sunken);
        downloadList->setLineWidth(2);
        downloadList->setDragEnabled(true);
        downloadList->setDragDropMode(QAbstractItemView::DragDropMode::NoDragDrop);
        downloadList->setDefaultDropAction(Qt::DropAction::IgnoreAction);*/
        downloadList->setAlternatingRowColors(true);
        downloadList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerItem);
        downloadList->setHorizontalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);
        downloadList->setGridStyle(Qt::PenStyle::SolidLine);
        downloadList->setSortingEnabled(true);
        downloadList->setWordWrap(false);
        /*downloadList->setCornerButtonEnabled(false);*/
        downloadList->setColumnCount(6);
        downloadList->setHorizontalHeaderLabels({ "Name", "URL", "Pages", "Size (Mb)", "Status", "Progress" });
        downloadList->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::Interactive);
        /*downloadList->horizontalHeader()->setCascadingSectionResizes(false);*/
        downloadList->horizontalHeader()->setProperty("showSortIndicator", QVariant(true));
        downloadList->horizontalHeader()->setStretchLastSection(true);
        downloadList->horizontalHeader()->setDragEnabled(true);
        downloadList->horizontalHeader()->setSectionsClickable(true);
        downloadList->horizontalHeader()->setSectionsMovable(true);
        


    //Setting up Spacer between downloadList and TextEdit
    QSpacerItem* horizontalSpacer = new QSpacerItem(748, 27, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

    //Setting urlInput
    urlInput = new QPlainTextEdit();
    urlInput->setMinimumSize(QSize(400, 20));
    urlInput->setMaximumSize(QSize(16777215, 120));

    //Setting up buttons 
    addURLButton = new QPushButton("Add URLs");
    addURLButton->setMaximumSize(80, 24);
    QPushButton* startScrapeButton = new QPushButton("Start Scraping!");
    startScrapeButton->setMaximumSize(100, 24);
    QPushButton* setDownloadDirectoryButton = new QPushButton("...");
    setDownloadDirectoryButton->setMaximumSize(23, 23);

    QHBoxLayout* buttonLayoutTab1 = new QHBoxLayout();
    buttonLayoutTab1->setSpacing(5);
    buttonLayoutTab1->setContentsMargins(30, 0, 0, 0);
    buttonLayoutTab1->setDirection(QBoxLayout::Direction(0));
    buttonLayoutTab1->addWidget(addURLButton, 0, Qt::Alignment(1));
    buttonLayoutTab1->addWidget(startScrapeButton, 0, Qt::Alignment(1));
    buttonLayoutTab1->addWidget(setDownloadDirectoryButton, 0, Qt::Alignment(1));
    buttonLayoutTab1->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));


    tab1VertLayout2->addWidget(downloadList);
    tab1VertLayout2->addItem(horizontalSpacer);
    tab1VertLayout2->addWidget(urlInput);

    tab1VertLayout->addLayout(tab1VertLayout2);
    tab1VertLayout->addLayout(buttonLayoutTab1);

    //Initialize thread pool with maximum concurrent tasks
    threadPool = new QThreadPool(this);
    threadPool->setMaxThreadCount(maxConcurrentDownloads);

    // Connect button click to startScraping function
    connect(startScrapeButton, &QPushButton::clicked, this, &WebScrapeGUI::startScraping);

    // Connect the "Add" button to addUrlToList slot
    connect(addURLButton, &QPushButton::clicked, this, &WebScrapeGUI::addUrlToList);

    //Connect setFileDestinationButton to the setDownloadDirectory slot
    connect(setDownloadDirectoryButton, &QPushButton::clicked, this, &WebScrapeGUI::setDownloadDirectory);


}

WebScrapeGUI::~WebScrapeGUI(){
    saveSettings(); //Save window size and position on close
    threadPool->waitForDone(); //Clear any remaining tasks.
   
}

void WebScrapeGUI::saveSettings(){
    QSettings settings("Shadow Wizard Money Gang", "WebScrapeGUI");
    settings.setValue("windowGeometry", saveGeometry()); //Save geometry (Size + position)
    settings.setValue("windowState", saveState()); //Save state (If max/Min/etc)
}

void WebScrapeGUI::restoreSettings() {
    QSettings settings("Shadow Wizard Money Gang", "WebScrapeGUI");
    restoreGeometry(settings.value("windowGeometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
}

void WebScrapeGUI::setDownloadDirectory()
{
    //Open a directory selection dialog
    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Download Directory"), 
                                                    QDir::homePath(), 
                                                    QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    //Check if a directory was chosen
    if (!dir.isEmpty())
    {
        downloadDirectory = dir;
        QMessageBox::information(this, tr("Download Directory Set"), tr("Download directory set to: %1").arg(dir));
    }
    else {
        QMessageBox::warning(this, tr("No Directory Selected"), tr("Please select a valid directory"));
    }
}

void WebScrapeGUI::addUrlToList() 
{

    // Get the text from the QPlainTextEdit
    QString inputText = urlInput->toPlainText();
    QStringList urlList = inputText.split('\n', Qt::SkipEmptyParts);

    // Loop through each URL in the list
    for (const QString& url : urlList) {
        QString trimmedUrl = url.trimmed();
        if (trimmedUrl.isEmpty()) continue;  // Skip empty lines
        QUrl testUrl(trimmedUrl);
        if (!testUrl.isValid() || testUrl.scheme().isEmpty() || testUrl.host().isEmpty()) {
            QMessageBox::warning(this, "Invalid URL", QString("Skipping invalid URL: %1").arg(trimmedUrl));
            continue;
        }

        // Prepare the ImageSet data
        ImageSet newImageSet;
        newImageSet.name = " ";
        newImageSet.url = trimmedUrl;
        newImageSet.pages = 0;
        newImageSet.sizeMb = 0.0;
        newImageSet.status = "Pending";
        newImageSet.progress = 0;

        // Add a new row to the table for this URL
        int rowCount = downloadList->rowCount();
        downloadList->insertRow(rowCount);

        // Set initial values for each column
        downloadList->setItem(rowCount, 0, new QTableWidgetItem(newImageSet.name));   // Name
        downloadList->setItem(rowCount, 1, new QTableWidgetItem(newImageSet.url)); // URL
        downloadList->setItem(rowCount, 2, new QTableWidgetItem(QString("-")));     // Pages placeholder
        downloadList->setItem(rowCount, 3, new QTableWidgetItem(QString("-")));       // Size placeholder
        downloadList->setItem(rowCount, 4, new QTableWidgetItem(newImageSet.status));     // Status

        // Create and add a progress bar for the Progress column
        QProgressBar* progressBar = new QProgressBar(this);
        progressBar->setRange(0, 100);
        progressBar->setValue(0);
        downloadList->setCellWidget(rowCount, 5, progressBar);

        //Store the ImageSet data in our list
        imageSets.append(newImageSet);
    }

    // Clear the URL input field after adding the URLs
    urlInput->clear();

}

void WebScrapeGUI::startScraping()
{
    //Enqueue all URLs to be processed
    for (int i = 0; i < imageSets.size(); ++i)
    {
        pendingUrls.enqueue(i); //Enqueue each URL by its row index
    }

    //Start the first batch of downloads
    for (int i = 0; i < maxConcurrentDownloads && !pendingUrls.isEmpty(); ++i)
    {
        startNextDownload();
    }
    return;
}

void WebScrapeGUI::startNextDownload()
{
    if (pendingUrls.isEmpty()) return; //No more URLs to scrape

    row = pendingUrls.dequeue(); //Get the next row in the queue
    if (row < 0 || row >= imageSets.size()) {
        qWarning() << "Invalid row index: " << row;
        return; 
    }

    ImageSet& imageSet = imageSets[row];
    imageSet.status = "Downloading";
    downloadList->item(row, 4)->setText(imageSet.status);

    QString downloadUrl(imageSet.url);
    urlToRowMap[downloadUrl] = row;
    webEngineView->load(downloadUrl);
}
void WebScrapeGUI::onPageLoadFinished(bool ok) {
    if (!ok) {
        qWarning() << "Failed to load page!";
        return;
    }

    QString loadedUrl = webEngineView->url().toString();

    // Find the corresponding row
    if (!urlToRowMap.contains(loadedUrl)) {
        qWarning() << "Loaded URL not found in mapping:" << loadedUrl;
        return;
    }

    row = urlToRowMap[loadedUrl];

    // Extract the HTML
    webEngineView->page()->toHtml([this](const QString& html) 
        {
        ImageSet& imageSet = imageSets[row];
        QString &loadedUrl = imageSet.url;
        imageSet.status = "Parsing HTML";

    //Test Case to ensure HTML is downloaded. If pass = Issue is further 
    QFile logObj("C:/Users/brand/Documents/logFile.txt");
    if (logObj.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&logObj);
        out << html;
        logObj.close();
        }

        // Pass the HTML to a DownloadTask for parsing and image downloads
        DownloadTask* task = new DownloadTask(html.toUtf8(), downloadDirectory, networkManager,imageSet.url, urlToRowMap);
        connect(task, &DownloadTask::downloadProgress, this, &WebScrapeGUI::updateDownloadProgress);
        connect(task, &DownloadTask::downloadCompleted, this, &WebScrapeGUI::handleDownloadCompleted);
        threadPool->start(task);
        });

    urlToRowMap.remove(loadedUrl);

    return;
}

void WebScrapeGUI::updateDownloadProgress(int row, int progress)
{
    QProgressBar* progressBar = qobject_cast<QProgressBar*>(downloadList->cellWidget(row, 5));
    if (progressBar) {
        progressBar->setValue(progress);
    }

}

void WebScrapeGUI::handleDownloadCompleted(int row, int numImages, double sizeMb)
{
    QProgressBar* progressBar = qobject_cast<QProgressBar*>(downloadList->cellWidget(row, 5));
    if (progressBar) {
        progressBar->setValue(100); //Ensure it reaches 100% on completetion
    }
    // Update the ImageSet struct and table with final details
    ImageSet& imageSet = imageSets[row];
    imageSet.status = "Complete";
    imageSet.pages = numImages;
    imageSet.sizeMb = sizeMb;

    downloadList->item(row, 2)->setText(QString::number(numImages)); //Update pages
    downloadList->item(row, 3)->setText(QString::number(sizeMb, 'f', 2) + " Mb"); //Update Size
    downloadList->item(row, 4)->setText(imageSet.status); //Update Status

    // Start the next download if there are pending URLs
    startNextDownload();
}