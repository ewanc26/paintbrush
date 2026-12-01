#include <stdio.h>
struct point { int x, y; };
struct rect { struct point min, max; };
struct node { int v; struct node *next; };
static struct point move(struct point p, int d) { p.x += d; return p; }
int main(void) {
    struct rect r = {{0, 0}, {3, 4}};
    struct point q = move(r.max, 10);
    printf("%d\n%d\n", q.x, r.max.x);
    struct point *pp = &q; pp->y = 99; printf("%d\n", q.y);
    struct node b = {2, 0}, a = {1, &b};
    printf("%d\n", a.next->v);
    b = a; printf("%d\n", b.v);
}
