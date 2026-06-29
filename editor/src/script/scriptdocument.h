#pragma once

#include <memory>

#include <Qsci/qsciscintilla.h>
#include <qmdisubwindow.h>

#include "datatypes/signal.h"

class Script;

class ScriptDocument : public QMdiSubWindow {
    std::shared_ptr<Script> script;
    SignalConnectionHolder scriptDeletionHandler;

    QsciScintilla* scintilla;

public:
    ScriptDocument(std::shared_ptr<Script> script, QWidget* parent = nullptr);
    ~ScriptDocument() override;

    inline std::shared_ptr<Script> getScript() { return script; }
    void moveCursor(int line);
};