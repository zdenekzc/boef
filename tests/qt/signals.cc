// signals.cc - Qt 5 program for cmm/test-qt-run.sh: signals of Qt connected to functions of C--
// (cminirt/qt/cmmqt.h: cmm_connect, cmm_connect_int, cmm_connect_str, cmm_connect_bool)

#include <QApplication>
#include <QPushButton>
#include <QSpinBox>
#include <QLineEdit>
#include <QCheckBox>
#include <cmmqt.h>
#include <stdio.h>

struct State
{
   int clicks;
   int value;
   int toggles;
};

static void on_click (void * data)
{
   State * s = (State *) data;
   s->clicks ++;
}

static void on_value (void * data, int value)
{
   State * s = (State *) data;
   s->value = value;
}

static void on_text (void * data, const QString * text)
{
   printf ("text %s (%d)\n", text->toUtf8 ().constData (), text->length ());
}

static void on_toggle (void * data, bool value)
{
   State * s = (State *) data;
   s->toggles ++;
   printf ("toggled %d\n", (int) value);
}

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   State st;
   st.clicks = 0;
   st.value = 0;
   st.toggles = 0;

   QPushButton button ("Press");
   printf ("connect %d\n", cmm_connect (&button, "clicked()", on_click, &st));
   button.click ();
   button.click ();
   button.click ();

   QSpinBox spin;
   cmm_connect_int (&spin, "valueChanged(int)", on_value, &st);
   spin.setValue (42);

   QLineEdit edit;
   cmm_connect_str (&edit, "textChanged(QString)", on_text, &st);
   edit.setText ("abc");
   edit.setText ("signal");

   QCheckBox check ("Check");
   cmm_connect_bool (&check, "toggled(bool)", on_toggle, &st);
   check.setChecked (true);
   check.setChecked (false);

   printf ("clicks %d value %d toggles %d\n", st.clicks, st.value, st.toggles);
   printf ("bad signal %d\n", cmm_connect (&button, "noSuchSignal()", on_click, &st));
   return 0;
}
