// QObject, QPaintDevice and QWidget: a class with two bases with virtual methods - a pointer to
// the second base is not the address of the object
class CObject { public: virtual ~CObject (); int objectData; };
class CDevice { public: virtual ~CDevice (); virtual int devType () const; int deviceData; };
class CInfo { public: int screen; };
class CWidget : public CObject, public CDevice
{
public:
    CWidget (int screen);
    virtual int devType () const;
    const CInfo & info () const;
    int widgetData;
    CInfo m_info;
};
const CInfo * c_info (const CDevice * pd);
