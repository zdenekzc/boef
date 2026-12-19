// QFixed of qfixed_p.h (Qt 4.4.3): a class with a constructor for a number and no conversion
// operator
struct MFixed
{
    int val;
    MFixed () : val (0) { }
    MFixed (int i) : val (i << 6) { }
    static MFixed fromReal (double r) { MFixed f; f.val = (int) (r * 64.0); return f; }
    inline double toReal () const { return ((double) val) / 64.0; }
    inline bool operator!= (const MFixed & other) const { return val != other.val; }
    inline bool operator== (const MFixed & other) const { return val == other.val; }
};
struct MFrame { MFixed contentsHeight; };
double layoutHeight (const MFrame * pd, bool percent, double value);
