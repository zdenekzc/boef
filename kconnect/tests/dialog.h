#ifndef KCONNECT_TEST_DIALOG_H
#define KCONNECT_TEST_DIALOG_H

/* Minimalni testovaci fixture pro DUChain; neslouzi k sestaveni Qt aplikace. */
#ifndef Q_OBJECT
#define Q_OBJECT
#endif
#ifndef slots
#define slots
#endif

class QWidget
{
};

class QDialog : public QWidget
{
public:
   explicit QDialog (QWidget * parent = nullptr) { (void) parent; }
};

class Dialog : public QDialog
{
   Q_OBJECT

public:
   explicit Dialog (QWidget * parent = nullptr);

private slots:
   void on_firstButton_clicked ();
};

#endif // KCONNECT_TEST_DIALOG_H
