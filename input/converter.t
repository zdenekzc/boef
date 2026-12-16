/* converter.t - second small Qt program with owner blocks (cmm.bin --qt-cpp / --qt-py):
   tabs (QTabWidget), slider, spin box and progress bar kept in sync by signal handlers,
   group box with radio buttons, combo box, text edit with a label. */

class Converter : public QMainWindow
{
   public:
   QTabWidget * tabs
   {
      QWidget * numbers
      {
         QVBoxLayout * number_layout
         {
            QSlider * slider
            {
               orientation = Qt::Horizontal;
               maximum = 100;
               value = 25;
               valueChanged () { spin->setValue (value ()); progress->setValue (value ()); }
            }
            QSpinBox * spin
            {
               maximum = 100;
               value = 25;
               valueChanged () { slider->setValue (value ()); }
            }
            QProgressBar * progress
            {
               maximum = 100;
               value = 25;
            }
         }
      }
      QWidget * texts
      {
         QVBoxLayout * text_layout
         {
            QGroupBox * group
            {
               title = "Case";
               QHBoxLayout * radio_layout
               {
                  QRadioButton * upper
                  {
                     text = "Upper";
                     checked = true;
                  }
                  QRadioButton * lower
                  {
                     text = "Lower";
                  }
               }
            }
            QComboBox * combo
            {
               editable = true;
            }
            QLineEdit * input
            {
               text = "Hello";
            }
            QPushButton * convert
            {
               text = "Convert";
               clicked ()
               {
                  if (upper->isChecked ())
                     result->setText (input->text ().toUpper ());
                  else
                     result->setText (input->text ().toLower ());
                  combo->addItem (result->text ());
               }
            }
            QLabel * result
            {
               text = "";
            }
         }
      }
   }
   QStatusBar * status
   {
      QLabel * info
      {
         text = "converter";
      }
   }
};

/* converter.t test: the handlers run without a screen, the results go to stdout */
void check (Converter * window)
{
   window->slider->setValue (60);
   printf ("spin %d progress %d\n", window->spin->value (), window->progress->value ());
   window->spin->setValue (40);
   printf ("slider %d progress %d\n", window->slider->value (), window->progress->value ());
   window->convert->click ();
   window->lower->setChecked (true);
   window->convert->click ();
   printf ("result hello %d combo %d\n", window->result->text () == "hello", window->combo->count ());
}

int main (int argc, char * * argv)
{
   QApplication * appl = new QApplication (argc, argv);
   Converter * window = new Converter;
   window->show ();
   if (argc > 1)
      check (window);
   else
      appl->exec ();
}
