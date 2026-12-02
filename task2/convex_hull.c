#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define TASK_THRESHOLD 10000

struct point_s {
    double x;
    double y;
};

struct hull_s {
    struct point_s* points;
    int size;
};

int compare_points(const void* a, const void* b) {
    struct point_s* p1 = (struct point_s*) a;
    struct point_s* p2 = (struct point_s*) b;

    if (p1->x < p2->x) return -1;
    if (p1->x > p2->x) return 1;
    if (p1->y < p2->y) return -1;
    if (p1->y > p2->y) return 1;

    return 0;
}

double cross_product(struct point_s a, struct point_s b, struct point_s c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

int next(int i, int n) {
    return (i + 1) % n;
}

int prev(int i, int n) {
    return (i - 1 + n) % n;
}

int find_rightmost(struct hull_s hull, int upper) {
    int index = 0;

    for (int i = 1; i < hull.size; ++i) {
        if (hull.points[i].x > hull.points[index].x || (hull.points[i].x == hull.points[index].x &&
             ((upper && hull.points[i].y > hull.points[index].y) || (!upper && hull.points[i].y < hull.points[index].y)))) {
            index = i;
        }
    }

    return index;
}

int find_leftmost(struct hull_s hull, int upper) {
    int index = 0;

    for (int i = 1; i < hull.size; ++i) {
        if (hull.points[i].x < hull.points[index].x || (hull.points[i].x == hull.points[index].x &&
             ((upper && hull.points[i].y > hull.points[index].y) || (!upper && hull.points[i].y < hull.points[index].y)))) {
            index = i;
        }
    }

    return index;
}

void find_supporting_tangent(struct hull_s left, struct hull_s right, int upper, int* left_index, int* right_index) {
    for (int i = 0; i < left.size; ++i) {
        for (int j = 0; j < right.size; ++j) {
            int valid = 1;
            for (int k = 0; k < left.size; ++k) {
                double cross = cross_product(left.points[i], right.points[j], left.points[k]);
                if ((upper && cross > 0) || (!upper && cross < 0)) {
                    valid = 0;
                    break;
                }
            }

            for (int k = 0; k < right.size && valid; ++k) {
                double cross = cross_product(left.points[i], right.points[j], right.points[k]);
                if ((upper && cross > 0) || (!upper && cross < 0)) {
                    valid = 0;
                    break;
                }
            }

            if (valid) {
                *left_index = i;
                *right_index = j;
                return;
            }
        }
    }

    *left_index = find_rightmost(left, upper);
    *right_index = find_leftmost(right, upper);
}

void find_upper_tangent(struct hull_s left, struct hull_s right, int* left_index, int* right_index) {
    int i = find_rightmost(left, 0);
    int j = find_leftmost(right, 0);

    if (left.size < 3 || right.size < 3) {
        find_supporting_tangent(left, right, 1, left_index, right_index);
        return;
    }

    int changed;

    do {
        changed = 0;

        while (cross_product(left.points[i], right.points[j], left.points[next(i, left.size)]) > 0) {
            i = next(i, left.size);
            changed = 1;
        }

        while (cross_product(left.points[i], right.points[j], right.points[prev(j, right.size)]) > 0) {
            j = prev(j, right.size);
            changed = 1;
        }

    } while (changed);

    *left_index = i;
    *right_index = j;
}

void find_lower_tangent(struct hull_s left, struct hull_s right, int* left_index, int* right_index) {
    int i = find_rightmost(left, 1);
    int j = find_leftmost(right, 1);

    if (left.size < 3 || right.size < 3) {
        find_supporting_tangent(left, right, 0, left_index, right_index);
        return;
    }

    int changed;
    do {
        changed = 0;
        while (cross_product(left.points[i], right.points[j], left.points[prev(i, left.size)]) < 0) {
            i = prev(i, left.size);
            changed = 1;
        }

        while (cross_product(left.points[i], right.points[j], right.points[next(j, right.size)]) < 0) {
            j = next(j, right.size);
            changed = 1;
        }

    } while (changed);

    *left_index = i;
    *right_index = j;
}

void add_point(struct hull_s* hull, struct point_s point) {
    hull->points[hull->size++] = point;
}

struct hull_s merge_hulls(struct hull_s left, struct hull_s right) {
    int left_top, right_top;
    int left_bottom, right_bottom;

    find_upper_tangent(left, right, &left_top, &right_top);
    find_lower_tangent(left, right, &left_bottom, &right_bottom);

    struct hull_s hull;
    hull.points = malloc((left.size + right.size) * sizeof(struct point_s));
    hull.size = 0;

    int i = right_bottom;
    while (1) {
        add_point(&hull, right.points[i]);

        if (i == right_top) break;

        i = next(i, right.size);
    }

    i = left_top;
    while (1) {
        add_point(&hull, left.points[i]);

        if (i == left_bottom) break;

        i = next(i, left.size);
    }

    free(left.points);
    free(right.points);
    return hull;
}

struct hull_s build_hull(struct point_s* points, int n) {
    struct hull_s hull;
    hull.points = malloc(2 * n * sizeof(struct point_s));
    hull.size = 0;

    if (n == 1) {
        add_point(&hull, points[0]);
        return hull;
    }

    if (n == 2) {
        add_point(&hull, points[0]);
        add_point(&hull, points[1]);
        return hull;
    }

    int k = 0;
    for (int i = 0; i < n; ++i) {
        while (k >= 2 && cross_product(hull.points[k - 2], hull.points[k - 1], points[i]) <= 0) {
            --k;
        }

        hull.points[k++] = points[i];
    }

    int t = k + 1;
    for (int i = n - 2; i >= 0; --i) {
        while (k >= t && cross_product(hull.points[k - 2], hull.points[k - 1], points[i]) <= 0) {
            --k;
        }

        hull.points[k++] = points[i];
    }
    hull.size = k - 1;
    return hull;
}

struct hull_s build_hull_parallel(struct point_s* points, int n) {
    if (n <= TASK_THRESHOLD) return build_hull(points, n);

    int mid = n / 2;

    struct hull_s left;
    struct hull_s right;

    #pragma omp task shared(left) firstprivate(points, mid)
    {
        left = build_hull_parallel(points, mid);
    }

    #pragma omp task shared(right) firstprivate(points, mid, n)
    {
        right = build_hull_parallel(points + mid, n - mid);
    }

    #pragma omp taskwait

    return merge_hulls(left, right);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Неверное количество аргументов.\n");
        return 1;
    }

    char* end;
    long thread_count_value = strtol(argv[1], &end, 10);

    if (*end != '\0' || thread_count_value <= 0) {
        fprintf(stderr, "Количество потоков должно быть положительным целым числом.\n");
        return 1;
    }

    int thread_count = (int) thread_count_value;

    int n;
    int rc = scanf("%d", &n);
    fprintf(stderr, "scanf rc=%d, n=%d\n", rc, n);
    if (rc != 1 || n <= 0) {
        fprintf(stderr, "Некорректный ввод.\n");
        return 1;
    }

    struct point_s* points = malloc(n * sizeof(struct point_s));

    for (int i = 0; i < n; ++i) {
        if (scanf("%lf %lf", &points[i].x, &points[i].y) != 2) {
            fprintf(stderr, "Неверное количество точек.\n");
            free(points);
            return 1;
        }
    }

    qsort(points, n, sizeof(struct point_s), compare_points);
    struct hull_s hull;
    double start = omp_get_wtime();

    #pragma omp parallel num_threads(thread_count)
    {
        #pragma omp single
        {
            hull = build_hull_parallel(points, n);
        }
    }

    double finish = omp_get_wtime();
    printf("%d\n", hull.size);

    for (int i = 0; i < hull.size; ++i) {
        printf("%.10lf %.10lf\n", hull.points[i].x, hull.points[i].y);
    }

    fprintf(stderr, "Время: %lf\n", finish - start);
    free(points);
    free(hull.points);
    return 0;
}