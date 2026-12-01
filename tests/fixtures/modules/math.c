/* The C counterpart of math.pbt. */
struct pair { int a, b; };
static int twice(int x) { return 2 * x; }
static int sum_pair(struct pair p) { return p.a + p.b; }
