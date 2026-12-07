// p0 is connected to p1 and all non-zero p2,p3,p4:
// Example (orientation is not specified):
//
// p3--p0--p1    (p4==0)
//     |
//    p2
//
struct Conn {
	int p0;
	int p1;
	int p2{0};
	int p3{0};
	int p4{0};
};
