struct P1 { typedef QByteArray (*Fn) (const QString & f); typedef QSize (*Gn) (const QSize & s); static Fn encoder; static Gn sizer;
  static QByteArray encode (const QString & s); static int len (const QString & s); static int area (const QSize & s); };
struct S1 { int scroll (const QRect & r); };
class Y1P;
struct Y1 { enum IFlag { A = 0, B = 1, C = 2 }; Q_DECLARE_FLAGS (IFlags, IFlag)
 Y1 (const QDir & dir, IFlags flags = A); Y1 (const QString & path, QDir::Filters filters, IFlags flags = A); virtual ~Y1 (); int get (); Y1P * d; };
struct I1 { QString name; int n; QStringList list; QPoint pos; };
