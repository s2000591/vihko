#pragma once
// Kehys, joka piirtää hehkuvan reunan sisältönsä ympärille, kun teemassa on hehku
// (Pumin hehkuvat paneelien reunat).

#include <QWidget>

class Hehkukehys : public QWidget {
    Q_OBJECT
public:
    explicit Hehkukehys(QWidget *sisalto, QWidget *parent = nullptr);
    void paivitaTeema();

protected:
    void paintEvent(QPaintEvent *e) override;
};
