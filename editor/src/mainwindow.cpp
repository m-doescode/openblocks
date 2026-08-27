#include <QSettings>
#include <QToolButton>
#include <fstream>
#include <memory>
#include <vector>

#include <miniaudio.h>
#include <pugixml.hpp>
#include <qclipboard.h>
#include <qdir.h>
#include <qevent.h>
#include <qglobal.h>
#include <qkeysequence.h>
#include <qlabel.h>
#include <qmdisubwindow.h>
#include <qmessagebox.h>
#include <qmimedata.h>
#include <qnamespace.h>
#include <qstylefactory.h>
#include <qstylehints.h>
#include <qtextcursor.h>
#include <qtextedit.h>
#include <qtoolbutton.h>
#include <qurl.h>

#include "./ui_mainwindow.h"
#include "aboutdialog.h"
#include "common.h"
#include "logger.h"
#include "mainwindow.h"
#include "objects/datamodel.h"
#include "objects/model.h"
#include "objects/part/part.h"
#include "objects/service/selection.h"
#include "placedocument.h"
#include "platform.h"
#include "rendering/assets.h"
#include "script/commandedit.h"
#include "script/scriptdocument.h"
#include "serialization/xml.h"
#include "undohistory.h"
#include "version.h"

bool worldSpaceTransforms = false;

inline bool isDarkMode() {
    // https://stackoverflow.com/a/78854851/16255372
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    const auto scheme = QGuiApplication::styleHints()->colorScheme();
    return scheme == Qt::ColorScheme::Dark;
#else
    const QPalette defaultPalette;
    const auto text = defaultPalette.color(QPalette::WindowText);
    const auto window = defaultPalette.color(QPalette::Window);
    return text.lightness() > window.lightness();
#endif // QT_VERSION
}

QtMessageHandler defaultMessageHandler = nullptr;

void logQtMessage(QtMsgType type, const QMessageLogContext& context,
                  const QString& msg) {
    // Logger::log("[Qt] " + msg.toStdString(),
    // QT_MESSAGE_TYPE_TO_LOG_LEVEL[type]);
    Logger::LogLevel logLevel = type == QtMsgType::QtFatalMsg
                                            ? Logger::LogLevel::FATAL_ERROR
                                            : Logger::LogLevel::DEBUG;
    Logger::log("[Qt] " + msg.toStdString(), logLevel);

    // if (defaultMessageHandler) defaultMessageHandler(type, context, msg);
}

extern ma_engine miniaudio;
inline void playSound(QString path) {
    ma_engine_play_sound(&miniaudio, path.toStdString().c_str(), NULL);
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    loadState();

    gDataModel->Init();

    ui->setupUi(this);
    setMouseTracking(true);

    setWindowTitle(QString() + "Openblocks Editor " + BUILD_VERSION);
    setWindowIcon(QIcon(QString::fromStdString(
                resolveAssetPath("assets/icons/editor.png"))));

    ui->actionRedo->setShortcuts(
                { QKeySequence("Ctrl+Shift+Z"), QKeySequence("Ctrl+Y") });

    QIcon::setThemeSearchPaths(QIcon::themeSearchPaths() +
                               QStringList{ QString::fromStdString(
                                           resolveAssetPath("assets/icons")) });

// Force theme under windows
#ifdef _WIN32
    QIcon::setThemeName("editor");
#else
    if (isDarkMode())
        QIcon::setFallbackThemeName("editor-dark");
    else
        QIcon::setFallbackThemeName("editor");
#endif

    // qApp->setStyle(QStyleFactory::create("fusion"));
    defaultMessageHandler = qInstallMessageHandler(logQtMessage);

    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);

    connect(ui->actionQuit, &QAction::triggered, [&]() { this->close(); });

    ui->explorerView->buildContextMenu();

    connectActionHandlers();

    // Add open recents menu
    refreshRecentsMenu();
    for (QObject* child : ui->fileTools->children()) {
        if (auto toolButton = dynamic_cast<QToolButton*>(child)) {
            if (toolButton->defaultAction() != ui->actionOpen) continue;

            // https://stackoverflow.com/a/12283957/16255372
            // https://stackoverflow.com/a/5365184/16255372

            toolButton->setMenu(recentsMenu);
            toolButton->setPopupMode(QToolButton::MenuButtonPopup);
        }
    }

    // Add open recents dropdown to file menu
    auto actions = ui->menuFile->actions();
    for (int i = 0; i < actions.size(); i++) {
        if (actions[i] != ui->actionOpen) continue;

        ui->menuFile->insertMenu((i + 1) < actions.size() ? actions[i + 1]
                                                          : nullptr,
                                 recentsMenu);
    }

    // ui->explorerView->Init(ui);
    placeDocument = new PlaceDocument(this);
    placeDocument->setAttribute(Qt::WA_DeleteOnClose, true);
    ui->mdiArea->addSubWindow(placeDocument);
    ui->mdiArea->currentSubWindow()->showMaximized();
    ui->mdiArea->findChild<QTabBar*>()->setExpanding(false);
    placeDocument->init();
    ui->propertiesView->init();

    ui->mdiArea->setTabsClosable(true);

    // Undo/Redo
    ui->actionUndo->setEnabled(false);
    ui->actionRedo->setEnabled(false);

    undoManager.SetUndoStateListener([&]() { updateToolbars(); });

    setUpCommandBar();

#ifndef NDEBUG
    // https://stackoverflow.com/a/17631703/16255372
    // Add shortcut for reloading most recent file
    QAction* reloadMostRecent = new QAction();
    reloadMostRecent->setShortcut(Qt::Key_R | Qt::CTRL);
    connect(reloadMostRecent, &QAction::triggered, [this, reloadMostRecent]() {
        recentsMenu->actions()[0]->trigger();
        removeAction(reloadMostRecent);
    });
    addAction(reloadMostRecent);
#endif

    updateToolbars();
}

void MainWindow::closeEvent(QCloseEvent* evt) {
    saveState();
#ifdef NDEBUG
    // Ask if the user wants to save their changes
    // https://stackoverflow.com/a/33890731
    QMessageBox msgBox;
    msgBox.setText("Save changes before creating new document?");
    msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard |
                              QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Save);
    int result = msgBox.exec();

    if (result == QMessageBox::Cancel) return evt->ignore();
    if (result == QMessageBox::Save) {
        std::optional<std::string> path;
        if (!gDataModel->HasFile()) {
            path = openFileDialog(
                        "Openblocks Level (*.obl)", ".obl",
                        QFileDialog::AcceptSave,
                        QString::fromStdString("Save " + gDataModel->name));
            if (!path || path == "") return evt->ignore();
        }

        gDataModel->SaveToFile(path);
    }
#endif
}

void MainWindow::refreshRecentsMenu() {
    if (!recentsMenu) recentsMenu = new QMenu();

    recentsMenu->setTitle("Open Recent");
    recentsMenu->setIcon(QIcon::fromTheme("document-open-recent"));

    recentsMenu->clear(); // Actions not shown in any other menu are
                          // automatically deleted
    // Fesiug: I changed this to URL! 2026-02-23
    // Item is defined below.
    for (QUrl url : recentFiles) {
        QAction* itemAction = new QAction();
        QString item = url.toString();

        // Fesiug:
        // These could use native paths and separators, like Kate does
        // https://doc.qt.io/qtcreator-extending/utils-filepath.html
        // This comes from Kate, in /apps/lib/ktexteditor_utils.cpp
        // line 348, fbf2d5b8f3add0daddff8b75a2748514615c8979
        // https://invent.kde.org/utilities/kate
        const QString homePath = QDir::homePath();
        QString path = url.toDisplayString(QUrl::PreferLocalFile |
                                           QUrl::StripTrailingSlash);
        path = QString::fromStdString(
                    platform::transformHostPath(path.toStdString()));
        if (path.startsWith(homePath)) {
            path = QLatin1String("~") +
                   path.right(path.length() - homePath.length());
        }
        itemAction->setText(url.fileName() + " [" + path + "]");
        recentsMenu->addAction(itemAction);

        connect(itemAction, &QAction::triggered, [item, this] {
            if (!QFile::exists(item)) {
                QMessageBox::warning(this, "File not found",
                                     "The file '" + item +
                                                 "' could not longer be found "
                                                 "at that location.");
                return;
            }

            std::shared_ptr<DataModel> newModel =
                        DataModel::LoadFromFile(item.toStdString());
            editModeDataModel = newModel;
            gDataModel = newModel;
            newModel->Init();
            ui->explorerView->updateRoot(newModel);

            // Reset running state
            placeDocument->setRunState(RUN_STOPPED);
            undoManager.Reset();
            updateToolbars();
            pushRecentFile(item);
        });
    }

    if (recentsMenu->isEmpty()) {
        QAction* emptyAction = new QAction("No recents");
        emptyAction->setEnabled(false);
        recentsMenu->addAction(emptyAction);
    }
}

void MainWindow::loadState() {
    QSettings settings("openblocks");
    recentFiles = settings.value("recentFiles").toStringList();
}

void MainWindow::saveState() {
    QSettings settings("openblocks");
    settings.setValue("recentFiles", recentFiles);
}

void MainWindow::pushRecentFile(QString file) {
    // https://www.walletfox.com/course/qtopenrecentfiles.php
    recentFiles.removeAll(file);
    recentFiles.prepend(file);
    while (recentFiles.size() > 10)
        recentFiles.removeLast();

    refreshRecentsMenu();
    saveState();
}

void MainWindow::setUpCommandBar() {
    CommandEdit* commandEdit;
    QToolBar* commandBar = ui->commandBar;
    commandBar->layout()->setSpacing(5);
    commandBar->addWidget(new QLabel(tr("Command ")));
    commandBar->addWidget(commandEdit = new CommandEdit());
}

void MainWindow::connectActionHandlers() {
    connect(ui->actionToolSelect, &QAction::triggered, this, [&]() {
        selectedTool = TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolMove, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_MOVE : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolScale, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_SCALE : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolRotate, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_ROTATE : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolInteract, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_INTERACT : TOOL_SELECT;
        updateToolbars();
    });

    connect(ui->actionToolSmooth, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_SMOOTH : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolGlue, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_GLUE : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolWeld, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_WELD : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolStuds, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_STUDS : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolInlets, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_INLETS : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolUniversal, &QAction::triggered, this,
            [&](bool state) {
                selectedTool = state ? TOOL_UNIVERSAL : TOOL_SELECT;
                updateToolbars();
            });
    connect(ui->actionToolHinge, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_HINGE : TOOL_SELECT;
        updateToolbars();
    });
    connect(ui->actionToolMotor, &QAction::triggered, this, [&](bool state) {
        selectedTool = state ? TOOL_MOTOR : TOOL_SELECT;
        updateToolbars();
    });
    ui->actionToolSelect->setChecked(true);
    selectedTool = TOOL_SELECT;

    connect(ui->actionGridSnap1, &QAction::triggered, this, [&]() {
        snappingMode = GridSnappingMode::SNAP_1_STUD;
        updateToolbars();
    });
    connect(ui->actionGridSnap05, &QAction::triggered, this, [&]() {
        snappingMode = GridSnappingMode::SNAP_05_STUDS;
        updateToolbars();
    });
    connect(ui->actionGridSnapOff, &QAction::triggered, this, [&]() {
        snappingMode = GridSnappingMode::SNAP_OFF;
        updateToolbars();
    });
    ui->actionGridSnap1->setChecked(true);
    snappingMode = GridSnappingMode::SNAP_1_STUD;

    connect(ui->actionToggleEditSounds, &QAction::triggered, this,
            [&](bool state) {
                editSoundEffects = state;
                ui->actionToggleEditSounds->setIcon(QIcon::fromTheme(
                            editSoundEffects ? "audio-volume-high"
                                             : "audio-volume-muted"));
            });
    ui->actionToggleEditSounds->setChecked(true);

    connect(ui->actionRunSimulation, &QAction::triggered, this, [&]() {
        RunState prevState = placeDocument->runState();
        placeDocument->setRunState(RUN_RUNNING);

        if (prevState == RUN_STOPPED) ui->explorerView->updateRoot(gDataModel);
        updateToolbars();
    });

    connect(ui->actionPauseSimulation, &QAction::triggered, this, [&]() {
        placeDocument->setRunState(RUN_PAUSED);
        updateToolbars();
    });

    connect(ui->actionStopSimulation, &QAction::triggered, this, [&]() {
        placeDocument->setRunState(RUN_STOPPED);
        ui->explorerView->updateRoot(gDataModel);
        updateToolbars();
    });

    ui->actionRunSimulation->setEnabled(true);
    ui->actionPauseSimulation->setEnabled(false);
    ui->actionStopSimulation->setEnabled(false);

    connect(ui->actionToggleSpace, &QAction::triggered, this, [&]() {
        worldSpaceTransforms = !worldSpaceTransforms;
        updateToolbars();
        if (worldSpaceTransforms) {
            ui->actionToggleSpace->setText("World");
            ui->actionToggleSpace->setIcon(QIcon::fromTheme("space-global"));
        } else {
            ui->actionToggleSpace->setText("Local");
            ui->actionToggleSpace->setIcon(QIcon::fromTheme("space-local"));
        }
    });

    connect(ui->actionNew, &QAction::triggered, this, [&]() {
// Don't ask for confirmation if running a debug build (makes development
// easier)
#ifdef NDEBUG
        // Ask if the user wants to save their changes
        // https://stackoverflow.com/a/33890731
        QMessageBox msgBox;
        msgBox.setText("Save changes before creating new document?");
        msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard |
                                  QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Save);
        int result = msgBox.exec();

        if (result == QMessageBox::Cancel) return;
        if (result == QMessageBox::Save) {
            std::optional<std::string> path;
            if (!gDataModel->HasFile()) {
                path = openFileDialog(
                            "Openblocks Level (*.obl)", ".obl",
                            QFileDialog::AcceptSave,
                            QString::fromStdString("Save " + gDataModel->name));
                if (!path || path == "") return;
            }

            gDataModel->SaveToFile(path);
        }
#endif

        // TODO: Also remove this (the reason this is here is because all parts
        // are expected to be deleted before their parent DataModel is. So it
        // expects rigidBody to not be null, and tries to destroy it, causing a
        // segfault since it's already been destroyed. This is important for the
        // later code. TL;DR: This stinks and I need to fix it.)
        placeDocument->placeWidget->lastPart = Part::New();

        editModeDataModel = DataModel::New();
        gDataModel = editModeDataModel;
        gDataModel->Init();
        ui->explorerView->updateRoot(gDataModel);

        // Reset running state
        placeDocument->setRunState(RUN_STOPPED);
        undoManager.Reset();
        updateToolbars();

        // Baseplate
        gWorkspace()->AddChild(
                    placeDocument->placeWidget->lastPart = Part::New({
                                .position = glm::vec3(0, -5, 0),
                                .rotation = glm::vec3(0),
                                .size = glm::vec3(512, 1.2, 512),
                                .color = glm::vec3(0.388235, 0.372549,
                                                   0.384314),
                                .anchored = true,
                                .locked = true,
                    }));
        placeDocument->placeWidget->lastPart->name = "Baseplate";
        // TODO: (tgr) Physics refactor (sync)
        //         gWorkspace()->SyncPartPhysics(placeDocument->placeWidget->lastPart);
    });

    connect(ui->actionSave, &QAction::triggered, this, [&]() {
        std::optional<std::string> path;
        if (!editModeDataModel->HasFile()) {
            path = openFileDialog(
                        "Openblocks Level (*.obl)", ".obl",
                        QFileDialog::AcceptSave,
                        QString::fromStdString("Save " +
                                               editModeDataModel->name));
            if (!path || path == "") return;
        }

        editModeDataModel->SaveToFile(path);
        if (path) pushRecentFile(QString::fromStdString(path.value()));
    });

    connect(ui->actionSaveAs, &QAction::triggered, this, [&]() {
        std::optional<std::string> path = openFileDialog(
                    "Openblocks Level (*.obl)", ".obl", QFileDialog::AcceptSave,
                    QString::fromStdString("Save as " +
                                           editModeDataModel->name));
        if (!path || path == "") return;

        editModeDataModel->SaveToFile(path);
        if (path) pushRecentFile(QString::fromStdString(path.value()));
    });

    connect(ui->actionOpen, &QAction::triggered, this, [&]() {
        std::optional<std::string> path =
                    openFileDialog("Openblocks Level (*.obl)", ".obl",
                                   QFileDialog::AcceptOpen);
        if (!path || path == "") return;

        // // See TODO: Also remove this (the reaso
        // ui->mainWidget->lastPart = Part::New();

        // simulationInit();
        std::shared_ptr<DataModel> newModel =
                    DataModel::LoadFromFile(path.value());
        editModeDataModel = newModel;
        gDataModel = newModel;
        newModel->Init();
        ui->explorerView->updateRoot(newModel);

        // Reset running state
        placeDocument->setRunState(RUN_STOPPED);
        undoManager.Reset();
        updateToolbars();
        if (path) pushRecentFile(QString::fromStdString(path.value()));
    });

    connect(ui->actionDelete, &QAction::triggered, this, [&]() {
        UndoState historyState;
        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        for (std::weak_ptr<Instance> inst : selection->Get()) {
            if (inst.expired()) continue;
            historyState.push_back(UndoStateInstanceRemoved{
                        inst.lock(), inst.lock()->GetParent() });
            inst.lock()->SetParent(nullptr);
        }
        selection->Set({});
        historyState.push_back(
                    UndoStateSelectionChanged{ selection->Get(), {} });
        undoManager.PushState(historyState);
    });

    connect(ui->actionCopy, &QAction::triggered, this, [&]() {
        pugi::xml_document rootDoc;
        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        for (std::weak_ptr<Instance> inst : selection->Get()) {
            if (inst.expired()) continue;
            xml::serializeInstance(rootDoc, inst.lock());
        }

        std::ostringstream encoded;
        rootDoc.save(encoded);

        QMimeData* mimeData = new QMimeData;
        mimeData->setData("application/xml",
                          QByteArray::fromStdString(encoded.str()));
        QApplication::clipboard()->setMimeData(mimeData);
    });

    connect(ui->actionCut, &QAction::triggered, this, [&]() {
        UndoState historyState;
        pugi::xml_document rootDoc;
        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        for (std::weak_ptr<Instance> inst : selection->Get()) {
            if (inst.expired()) continue;
            historyState.push_back(UndoStateInstanceRemoved{
                        inst.lock(), inst.lock()->GetParent() });
            xml::serializeInstance(rootDoc, inst.lock());
            inst.lock()->SetParent(nullptr);
        }
        selection->Set({});
        historyState.push_back(
                    UndoStateSelectionChanged{ selection->Get(), {} });
        undoManager.PushState(historyState);

        std::ostringstream encoded;
        rootDoc.save(encoded);

        QMimeData* mimeData = new QMimeData;
        mimeData->setData("application/xml",
                          QByteArray::fromStdString(encoded.str()));
        QApplication::clipboard()->setMimeData(mimeData);
    });

    connect(ui->actionPaste, &QAction::triggered, this, [&]() {
        UndoState historyState;
        const QMimeData* mimeData = QApplication::clipboard()->mimeData();
        if (!mimeData || !mimeData->hasFormat("application/xml")) return;
        QByteArray bytes = mimeData->data("application/xml");
        std::string encoded = bytes.toStdString();

        pugi::xml_document rootDoc;
        rootDoc.load_string(encoded.c_str());

        for (pugi::xml_node instNode : rootDoc.children()) {
            result<std::shared_ptr<Instance>, NoSuchInstance> inst =
                        xml::deserializeInstance(instNode);
            if (!inst) {
                inst.logError();
                continue;
            }
            historyState.push_back(UndoStateInstanceCreated{ inst.expect(),
                                                             gWorkspace() });
            gWorkspace()->AddChild(inst.expect());
        }

        undoManager.PushState(historyState);
    });

    connect(ui->actionPasteInto, &QAction::triggered, this, [&]() {
        UndoState historyState;
        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        if (selection->Get().size() != 1) return;

        std::shared_ptr<Instance> selectedParent = selection->Get()[0];

        const QMimeData* mimeData = QApplication::clipboard()->mimeData();
        if (!mimeData || !mimeData->hasFormat("application/xml")) return;
        QByteArray bytes = mimeData->data("application/xml");
        std::string encoded = bytes.toStdString();

        pugi::xml_document rootDoc;
        rootDoc.load_string(encoded.c_str());

        for (pugi::xml_node instNode : rootDoc.children()) {
            result<std::shared_ptr<Instance>, NoSuchInstance> inst =
                        xml::deserializeInstance(instNode);
            if (!inst) {
                inst.logError();
                continue;
            }
            historyState.push_back(UndoStateInstanceCreated{ inst.expect(),
                                                             selectedParent });
            selectedParent->AddChild(inst.expect());
        }

        undoManager.PushState(historyState);
    });

    connect(ui->actionGroupObjects, &QAction::triggered, this, [&]() {
        UndoState historyState;
        auto model = Model::New();
        std::shared_ptr<Instance> firstParent;

        bool done = false;
        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        for (auto object : selection->Get()) {
            if (!firstParent && object->GetParent() != nullptr)
                firstParent = object->GetParent();
            historyState.push_back(UndoStateInstanceReparented{
                        object, object->GetParent(), model });
            object->SetParent(model);
            done = true;
        }

        if (!done) return;

        // Technically not how it works in the actual studio, but it's not an
        // API-breaking change and I think this implementation is more useful so
        // I'm sticking with it
        if (firstParent == nullptr) firstParent = gWorkspace();
        historyState.push_back(UndoStateInstanceCreated{ model, firstParent });
        model->SetParent(firstParent);

        historyState.push_back(
                    UndoStateSelectionChanged{ selection->Get(), { model } });
        undoManager.PushState(historyState);
        selection->Set({ model });
        playSound("./assets/excluded/electronicpingshort.wav");
    });

    connect(ui->actionUngroupObjects, &QAction::triggered, this, [&]() {
        UndoState historyState;
        std::vector<std::shared_ptr<Instance>> newSelection;

        bool done = false;
        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        for (auto model : selection->Get()) {
            // Not a model, skip
            if (!model->IsA<Model>()) {
                newSelection.push_back(model);
                continue;
            }
            done = true;

            for (auto object : model->GetChildren()) {
                historyState.push_back(UndoStateInstanceReparented{
                            object, object->GetParent(), model->GetParent() });
                object->SetParent(model->GetParent());
                newSelection.push_back(object);
            }

            historyState.push_back(
                        UndoStateInstanceRemoved{ model, model->GetParent() });
            model->SetParent(nullptr);
        }

        if (!done) return;

        historyState.push_back(UndoStateSelectionChanged{ selection->Get(),
                                                          newSelection });
        undoManager.PushState(historyState);
        selection->Set(newSelection);
        playSound("./assets/excluded/electronicpingshort.wav");
    });

    connect(ui->actionSaveModel, &QAction::triggered, this, [&]() {
        std::optional<std::string> path =
                    openFileDialog("Openblocks Model (*.obm)", ".obm",
                                   QFileDialog::AcceptSave);
        if (!path) return;
        std::ofstream outStream(path.value());

        // Serialized XML for exporting
        pugi::xml_document modelDoc;
        pugi::xml_node modelRoot = modelDoc.append_child("openblocks");

        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        for (std::weak_ptr<Instance> inst : selection->Get()) {
            if (inst.expired()) continue;
            xml::serializeInstance(modelRoot, inst.lock());
        }

        modelDoc.save(outStream);
    });

    connect(ui->actionInsertModel, &QAction::triggered, this, [&]() {
        UndoState historyState;
        std::shared_ptr<Selection> selection =
                    gDataModel->GetService<Selection>();
        if (selection->Get().size() != 1) return;
        std::shared_ptr<Instance> selectedParent = selection->Get()[0];

        std::optional<std::string> path =
                    openFileDialog("Openblocks Model (*.obm)", ".obm",
                                   QFileDialog::AcceptOpen);
        if (!path) return;
        std::ifstream inStream(path.value());

        pugi::xml_document modelDoc;
        modelDoc.load(inStream);

        for (pugi::xml_node instNode :
             modelDoc.child("openblocks").children("Item")) {
            result<std::shared_ptr<Instance>, NoSuchInstance> inst =
                        xml::deserializeInstance(instNode);
            if (!inst) {
                inst.logError();
                continue;
            }
            historyState.push_back(UndoStateInstanceCreated{ inst.expect(),
                                                             selectedParent });
            selectedParent->AddChild(inst.expect());
        }
    });

    connect(ui->actionUndo, &QAction::triggered, this,
            [&]() { undoManager.Undo(); });

    connect(ui->actionRedo, &QAction::triggered, this,
            [&]() { undoManager.Redo(); });

    connect(ui->actionAbout, &QAction::triggered, this, [this]() {
        AboutDialog* aboutDialog = new AboutDialog(this);
        aboutDialog->open();
    });
}

void MainWindow::openFile(std::string path) {
// Don't ask for confirmation if running a debug build (makes development
// easier)
#ifdef NDEBUG
    // Ask if the user wants to save their changes
    // https://stackoverflow.com/a/33890731
    QMessageBox msgBox;
    msgBox.setText("Save changes before creating new document?");
    msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard |
                              QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Save);
    int result = msgBox.exec();

    if (result == QMessageBox::Cancel) return;
    if (result == QMessageBox::Save) {
        std::optional<std::string> path;
        if (!gDataModel->HasFile()) {
            path = openFileDialog(
                        "Openblocks Level (*.obl)", ".obl",
                        QFileDialog::AcceptSave,
                        QString::fromStdString("Save " + gDataModel->name));
            if (!path || path == "") return;
        }

        gDataModel->SaveToFile(path);
    }
#endif

    std::shared_ptr<DataModel> newModel = DataModel::LoadFromFile(path);
    editModeDataModel = newModel;
    gDataModel = newModel;
    newModel->Init();
    ui->explorerView->updateRoot(newModel);

    // Reset running state
    placeDocument->setRunState(RUN_STOPPED);
    updateToolbars();
}

void MainWindow::updateToolbars() {
    if (placeDocument->runState() == RUN_STOPPED &&
        selectedTool == TOOL_INTERACT) {
        selectedTool = TOOL_SELECT;
    }

    ui->actionToolSelect->setChecked(selectedTool == TOOL_SELECT);
    ui->actionToolMove->setChecked(selectedTool == TOOL_MOVE);
    ui->actionToolScale->setChecked(selectedTool == TOOL_SCALE);
    ui->actionToolRotate->setChecked(selectedTool == TOOL_ROTATE);
    ui->actionToolInteract->setChecked(selectedTool == TOOL_INTERACT);

    ui->actionToolSmooth->setChecked(selectedTool == TOOL_SMOOTH);
    ui->actionToolGlue->setChecked(selectedTool == TOOL_GLUE);
    ui->actionToolWeld->setChecked(selectedTool == TOOL_WELD);
    ui->actionToolStuds->setChecked(selectedTool == TOOL_STUDS);
    ui->actionToolInlets->setChecked(selectedTool == TOOL_INLETS);
    ui->actionToolUniversal->setChecked(selectedTool == TOOL_UNIVERSAL);
    ui->actionToolHinge->setChecked(selectedTool == TOOL_HINGE);
    ui->actionToolMotor->setChecked(selectedTool == TOOL_MOTOR);

    ui->actionGridSnap1->setChecked(snappingMode ==
                                    GridSnappingMode::SNAP_1_STUD);
    ui->actionGridSnap05->setChecked(snappingMode ==
                                     GridSnappingMode::SNAP_05_STUDS);
    ui->actionGridSnapOff->setChecked(snappingMode ==
                                      GridSnappingMode::SNAP_OFF);

    editorToolHandles.worldMode =
                (selectedTool == TOOL_SCALE || selectedTool == TOOL_ROTATE)
                            ? false
                            : worldSpaceTransforms;
    editorToolHandles.nixAxes = selectedTool == TOOL_ROTATE;

    editorToolHandles.active =
                selectedTool > TOOL_SELECT && selectedTool < TOOL_INTERACT;
    editorToolHandles.handlesType =
                selectedTool == TOOL_MOVE     ? HandlesType::MoveHandles
                : selectedTool == TOOL_SCALE  ? HandlesType::ScaleHandles
                : selectedTool == TOOL_ROTATE ? HandlesType::RotateHandles
                                              : HandlesType::ScaleHandles;

    ui->actionRunSimulation->setEnabled(placeDocument->runState() !=
                                        RUN_RUNNING);
    ui->actionPauseSimulation->setEnabled(placeDocument->runState() ==
                                          RUN_RUNNING);
    ui->actionStopSimulation->setEnabled(placeDocument->runState() !=
                                         RUN_STOPPED);

    ui->actionUndo->setEnabled(undoManager.CanUndo() &&
                               placeDocument->runState() == RUN_STOPPED);
    ui->actionRedo->setEnabled(undoManager.CanRedo() &&
                               placeDocument->runState() == RUN_STOPPED);

    ui->actionToolInteract->setEnabled(placeDocument->runState() !=
                                       RUN_STOPPED);
}

std::optional<std::string>
MainWindow::openFileDialog(QString filter, QString defaultExtension,
                           QFileDialog::AcceptMode acceptMode, QString title) {
    QFileDialog dialog(this);
    if (title != "") dialog.setWindowTitle(title);
    dialog.setNameFilters(QStringList{ filter, "All Files (*)" });
    dialog.setDefaultSuffix(defaultExtension);
    dialog.setAcceptMode(acceptMode);
    if (!dialog.exec()) return std::nullopt;

    return dialog.selectedFiles().front().toStdString();
}

ScriptDocument* MainWindow::findScriptWindow(std::shared_ptr<Script> script) {
    for (QMdiSubWindow* window : ui->mdiArea->subWindowList()) {
        ScriptDocument* doc = dynamic_cast<ScriptDocument*>(window);
        if (doc == nullptr) continue;

        if (doc->getScript() == script) return doc;
    }
    return nullptr;
}

void MainWindow::openScriptDocument(std::shared_ptr<Script> script, int line) {
    // Document already exists, don't open it
    ScriptDocument* doc = findScriptWindow(script);
    if (doc != nullptr) {
        ui->mdiArea->setActiveSubWindow(doc);
        doc->setFocus();
        if (line > -1) doc->moveCursor(line);
        return;
    }

    doc = new ScriptDocument(script);
    doc->setAttribute(Qt::WA_DeleteOnClose, true);
    if (line > -1) doc->moveCursor(line);
    ui->mdiArea->addSubWindow(doc);
    ui->mdiArea->setActiveSubWindow(doc);
    doc->showMaximized();
    doc->setFocus();
}

void MainWindow::closeScriptDocument(std::shared_ptr<Script> script) {
    ScriptDocument* doc = findScriptWindow(script);
    if (doc == nullptr) return; // Script is not open
    ui->mdiArea->removeSubWindow(doc);
    ui->mdiArea->activeSubWindow()->showMaximized();
    doc->deleteLater();
}

MainWindow::~MainWindow() { delete ui; }
