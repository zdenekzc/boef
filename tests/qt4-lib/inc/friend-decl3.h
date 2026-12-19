// an operator declared as a friend, again in the namespace, then defined inline (operator== of
// QRect in qrect.h: friend Q_CORE_EXPORT_INLINE bool operator== (...); Q_CORE_EXPORT_INLINE bool
// operator== (...); inline bool operator== (...) { ... })
#define BOX_EXPORT_INLINE __attribute__((visibility("default"))) inline
class Box2
{
public:
    Box2 (int a, int b) : x (a), y (b) { }
    friend BOX_EXPORT_INLINE bool operator== (const Box2 &, const Box2 &);
    friend BOX_EXPORT_INLINE bool operator!= (const Box2 &, const Box2 &);
    friend inline const Box2 operator- (const Box2 &);
private:
    int x, y;
};
BOX_EXPORT_INLINE bool operator== (const Box2 &, const Box2 &);
BOX_EXPORT_INLINE bool operator!= (const Box2 &, const Box2 &);
inline bool operator== (const Box2 & a, const Box2 & b) { return a.x == b.x && a.y == b.y; }
inline bool operator!= (const Box2 & a, const Box2 & b) { return a.x != b.x || a.y != b.y; }
inline const Box2 operator- (const Box2 & a) { return Box2 (- a.x, - a.y); }
