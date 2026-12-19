// QStrokerOps / QDashStroker of qstroker_p.h (Qt 4.4.3): the first virtual methods of the class
// are defined inline after the class - the virtual table belongs to the unit that defines the
// first virtual method that is not inline (processCurrentSubpath)
class KOps
{
public:
    KOps ();
    virtual ~KOps ();
    virtual void begin (int data);
    virtual void end ();
    int total;
protected:
    virtual void process () = 0;
};
class KDash : public KOps
{
public:
    KDash (int step);
    virtual void begin (int data);
    virtual void end ();
protected:
    virtual void process ();
    int m_step;
};
inline void KDash::begin (int data)
{
    KOps::begin (data + m_step);
}
inline void KDash::end ()
{
    KOps::end ();
    total += 1000;
}
