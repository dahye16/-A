#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===== 기본 설정 ===== */

#define NAME_LEN 50
#define DATA_FILE "dataset_id_ascending.csv"
#define REPEAT_COUNT 1000   // 과제: 1000회 반복

typedef struct {
    int id;
    char name[NAME_LEN];
    char gender;   // 'M', 'F' 등
    int kor;
    int eng;
    int math;
    int sum;       // kor+eng+math
} Student;

typedef enum {
    KEY_ID,
    KEY_NAME,
    KEY_GENDER,
    KEY_SUM
} SortKey;

typedef enum {
    ORDER_ASC,
    ORDER_DESC
} SortOrder;

/* ===== 전역 상태(비교/메모리/정렬기준) ===== */

long long g_compare_count = 0;
long long g_mem_current = 0;
long long g_mem_peak = 0;

SortKey g_sort_key = KEY_ID;
SortOrder g_sort_order = ORDER_ASC;

/* ===== 메모리 카운팅용 래퍼 ===== */

void* my_malloc(size_t size) {
    void* p = malloc(size);
    if (p != NULL) {
        g_mem_current += (long long)size;
        if (g_mem_current > g_mem_peak) g_mem_peak = g_mem_current;
    }
    return p;
}

void my_free(void* p, size_t size) {
    if (p != NULL) {
        free(p);
        g_mem_current -= (long long)size;
        if (g_mem_current < 0) g_mem_current = 0;
    }
}

/* ===== 학생 비교 함수 ===== */

int student_compare(const Student* a, const Student* b) {
    g_compare_count++;

    int cmp = 0;
    switch (g_sort_key) {
    case KEY_ID:
        if (a->id < b->id) cmp = -1;
        else if (a->id > b->id) cmp = 1;
        else cmp = 0;
        break;

    case KEY_NAME:
        cmp = strcmp(a->name, b->name);
        break;

    case KEY_GENDER:
        if (a->gender < b->gender) cmp = -1;
        else if (a->gender > b->gender) cmp = 1;
        else cmp = 0;
        break;

    case KEY_SUM: {
        int sumA = a->sum;
        int sumB = b->sum;
        if (sumA < sumB) cmp = -1;
        else if (sumA > sumB) cmp = 1;
        else {
            // 동점 시: 국어, 영어, 수학 순으로 더 큰 사람 우선
            if (a->kor != b->kor)
                cmp = (a->kor < b->kor) ? -1 : 1;
            else if (a->eng != b->eng)
                cmp = (a->eng < b->eng) ? -1 : 1;
            else if (a->math != b->math)
                cmp = (a->math < b->math) ? -1 : 1;
            else
                cmp = 0;
        }
        break;
    }
    }

    if (g_sort_order == ORDER_DESC) cmp = -cmp;
    return cmp;
}

/* ===== CSV 로딩 ===== */
/* CSV 예: 1001,Kim,M,90,80,70 */

int load_students(const char* filename, Student** out_arr) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        perror("fopen");
        return 0;
    }

    int capacity = 100;
    int count = 0;
    Student* arr = (Student*)malloc(sizeof(Student) * capacity);
    char line[512];

    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '\n' || line[0] == '\r') continue;

        Student s;
        char gender_str[16];
        int parsed = sscanf(line, "%d,%49[^,],%15[^,],%d,%d,%d",
            &s.id, s.name, gender_str,
            &s.kor, &s.eng, &s.math);
        if (parsed != 6) continue;

        s.gender = gender_str[0];
        s.sum = s.kor + s.eng + s.math;

        if (count >= capacity) {
            capacity *= 2;
            arr = (Student*)realloc(arr, sizeof(Student) * capacity);
        }
        arr[count++] = s;
    }

    fclose(fp);
    *out_arr = arr;
    return count;
}

/* ===== 중복 체크 (Heap/Tree 스킵용) ===== */

int has_duplicate(const Student* arr, int n, SortKey key) {
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            int dup = 0;
            switch (key) {
            case KEY_ID:
                dup = (arr[i].id == arr[j].id);
                break;
            case KEY_NAME:
                dup = (strcmp(arr[i].name, arr[j].name) == 0);
                break;
            case KEY_GENDER:
                dup = (arr[i].gender == arr[j].gender);
                break;
            case KEY_SUM:
                dup = (arr[i].sum == arr[j].sum &&
                    arr[i].kor == arr[j].kor &&
                    arr[i].eng == arr[j].eng &&
                    arr[i].math == arr[j].math);
                break;
            }
            if (dup) return 1;
        }
    }
    return 0;
}

/* ===== 9개 정렬 알고리즘 구현 ===== */

typedef void (*SortFunc)(Student*, int);

/* 1. 버블 정렬 (Stable) */
void bubble_sort(Student* a, int n) {
    for (int i = 0; i < n - 1; ++i) {
        for (int j = 0; j < n - 1 - i; ++j) {
            if (student_compare(&a[j], &a[j + 1]) > 0) {
                Student tmp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = tmp;
            }
        }
    }
}

/* 2. 선택 정렬 (Unstable) */
void selection_sort(Student* a, int n) {
    for (int i = 0; i < n - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < n; ++j) {
            if (student_compare(&a[j], &a[best]) < 0) {
                best = j;
            }
        }
        if (best != i) {
            Student tmp = a[i];
            a[i] = a[best];
            a[best] = tmp;
        }
    }
}

/* 3. 삽입 정렬 (Stable) */
void insertion_sort(Student* a, int n) {
    for (int i = 1; i < n; ++i) {
        Student key = a[i];
        int j = i - 1;
        while (j >= 0 && student_compare(&a[j], &key) > 0) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

/* 4. 쉘 정렬 (보통 Unstable) */
void shell_sort(Student* a, int n) {
    for (int gap = n / 2; gap > 0; gap /= 2) {
        for (int i = gap; i < n; ++i) {
            Student temp = a[i];
            int j;
            for (j = i; j >= gap && student_compare(&a[j - gap], &temp) > 0; j -= gap) {
                a[j] = a[j - gap];
            }
            a[j] = temp;
        }
    }
}

/* 5. 퀵 정렬 (Unstable) */

int partition_q(Student* a, int left, int right) {
    Student pivot = a[(left + right) / 2];
    int i = left;
    int j = right;

    while (i <= j) {
        while (student_compare(&a[i], &pivot) < 0) i++;
        while (student_compare(&a[j], &pivot) > 0) j--;
        if (i <= j) {
            Student tmp = a[i];
            a[i] = a[j];
            a[j] = tmp;
            i++; j--;
        }
    }
    return i;
}

void quick_sort_rec(Student* a, int left, int right) {
    if (left >= right) return;
    int idx = partition_q(a, left, right);
    if (left < idx - 1) quick_sort_rec(a, left, idx - 1);
    if (idx < right)    quick_sort_rec(a, idx, right);
}

void quick_sort(Student* a, int n) {
    quick_sort_rec(a, 0, n - 1);
}

/* 6. 힙 정렬 (Unstable) */

void heapify(Student* a, int n, int i) {
    int largest = i;
    int l = 2 * i + 1;
    int r = 2 * i + 2;

    if (l < n && student_compare(&a[l], &a[largest]) > 0) largest = l;
    if (r < n && student_compare(&a[r], &a[largest]) > 0) largest = r;

    if (largest != i) {
        Student tmp = a[i];
        a[i] = a[largest];
        a[largest] = tmp;
        heapify(a, n, largest);
    }
}

void heap_sort(Student* a, int n) {
    for (int i = n / 2 - 1; i >= 0; --i)
        heapify(a, n, i);
    for (int i = n - 1; i > 0; --i) {
        Student tmp = a[0];
        a[0] = a[i];
        a[i] = tmp;
        heapify(a, i, 0);
    }
}

/* 7. 병합 정렬 (Stable) */

void merge(Student* a, Student* temp, int left, int mid, int right) {
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        if (student_compare(&a[i], &a[j]) <= 0)
            temp[k++] = a[i++];
        else
            temp[k++] = a[j++];
    }
    while (i <= mid) temp[k++] = a[i++];
    while (j <= right) temp[k++] = a[j++];

    for (i = left; i <= right; ++i)
        a[i] = temp[i];
}

void merge_sort_rec(Student* a, Student* temp, int left, int right) {
    if (left >= right) return;
    int mid = (left + right) / 2;
    merge_sort_rec(a, temp, left, mid);
    merge_sort_rec(a, temp, mid + 1, right);
    merge(a, temp, left, mid, right);
}

void merge_sort(Student* a, int n) {
    Student* temp = (Student*)my_malloc(sizeof(Student) * n);
    if (!temp) return;
    merge_sort_rec(a, temp, 0, n - 1);
    my_free(temp, sizeof(Student) * n);
}

/* 8. 기수 정렬 (Radix, Stable, 정수 key 전용) */

int get_key_value(const Student* s) {
    if (g_sort_key == KEY_ID) return s->id;
    if (g_sort_key == KEY_SUM) return s->sum;
    if (g_sort_key == KEY_GENDER) {
        // 성별을 0/1/2 같은 int로 매핑해서 stable counting 정렬
        if (s->gender == 'F' || s->gender == 'f') return 0;
        if (s->gender == 'M' || s->gender == 'm') return 1;
        return 2; // 기타
    }
    // NAME은 여기서 처리하지 않음 (main에서 Radix skip)
    return 0;
}

void radix_counting_sort(Student* a, int n, int exp, int base) {
    int* count = (int*)my_malloc(sizeof(int) * base);
    if (!count) return;
    for (int i = 0; i < base; ++i) count[i] = 0;

    Student* output = (Student*)my_malloc(sizeof(Student) * n);
    if (!output) {
        my_free(count, sizeof(int) * base);
        return;
    }

    for (int i = 0; i < n; ++i) {
        int key = get_key_value(&a[i]);
        int digit = (key / exp) % base;
        if (digit < 0) digit = -digit;
        if (digit >= base) digit = base - 1;
        count[digit]++;
    }

    for (int i = 1; i < base; ++i)
        count[i] += count[i - 1];

    for (int i = n - 1; i >= 0; --i) {
        int key = get_key_value(&a[i]);
        int digit = (key / exp) % base;
        if (digit < 0) digit = -digit;
        if (digit >= base) digit = base - 1;
        output[count[digit] - 1] = a[i];
        count[digit]--;
    }

    for (int i = 0; i < n; ++i)
        a[i] = output[i];

    my_free(output, sizeof(Student) * n);
    my_free(count, sizeof(int) * base);
}

void radix_sort(Student* a, int n) {
    // KEY_ID, KEY_SUM: 10진수 LSD radix
    // KEY_GENDER: 값 범위 작으니 exp=1, base=3 한 번만 돌려도 됨
    if (g_sort_key == KEY_GENDER) {
        // base=3: F,M,기타
        radix_counting_sort(a, n, 1, 3);
        if (g_sort_order == ORDER_DESC) {
            for (int i = 0; i < n / 2; ++i) {
                Student tmp = a[i];
                a[i] = a[n - 1 - i];
                a[n - 1 - i] = tmp;
            }
        }
        // 비교 기반 정렬이 아니므로 g_compare_count는 거의 0
        return;
    }

    if (g_sort_key != KEY_ID && g_sort_key != KEY_SUM) {
        // NAME 등에서는 Radix 사용 안 함 (main에서 호출 자체를 안 하게 함)
        return;
    }

    int max = get_key_value(&a[0]);
    for (int i = 1; i < n; ++i) {
        int v = get_key_value(&a[i]);
        if (v > max) max = v;
    }

    for (int exp = 1; max / exp > 0; exp *= 10)
        radix_counting_sort(a, n, exp, 10);

    if (g_sort_order == ORDER_DESC) {
        for (int i = 0; i < n / 2; ++i) {
            Student tmp = a[i];
            a[i] = a[n - 1 - i];
            a[n - 1 - i] = tmp;
        }
    }
}

/* 9. 트리 정렬 (BST, 중복 없는 key에서만 사용) */

typedef struct TreeNode {
    Student data;
    struct TreeNode* left;
    struct TreeNode* right;
} TreeNode;

TreeNode* create_node(const Student* s) {
    TreeNode* node = (TreeNode*)my_malloc(sizeof(TreeNode));
    if (!node) return NULL;
    node->data = *s;
    node->left = node->right = NULL;
    return node;
}

TreeNode* insert_bst(TreeNode* root, const Student* s) {
    if (!root) return create_node(s);
    int cmp = student_compare(s, &root->data);
    if (cmp < 0)
        root->left = insert_bst(root->left, s);
    else
        root->right = insert_bst(root->right, s); // 중복 없는 key에서만 사용
    return root;
}

void inorder_traversal(TreeNode* root, Student* a, int* idx) {
    if (!root) return;
    inorder_traversal(root->left, a, idx);
    a[(*idx)++] = root->data;
    inorder_traversal(root->right, a, idx);
}

void free_bst(TreeNode* root) {
    if (!root) return;
    free_bst(root->left);
    free_bst(root->right);
    my_free(root, sizeof(TreeNode));
}

void tree_sort(Student* a, int n) {
    TreeNode* root = NULL;
    for (int i = 0; i < n; ++i)
        root = insert_bst(root, &a[i]);
    int idx = 0;
    inorder_traversal(root, a, &idx);
    free_bst(root);
}

/* ===== 실험 실행 함수 ===== */

void run_sort_experiment(const char* sort_name,
    SortFunc sort_func,
    Student* src, int n,
    SortKey key, SortOrder order,
    int repeat) {

    Student* work = (Student*)malloc(sizeof(Student) * n);
    if (!work) {
        printf("Memory alloc failed for work array.\n");
        return;
    }

    long long total_comp = 0;
    long long total_mem = 0;

    for (int r = 0; r < repeat; ++r) {
        memcpy(work, src, sizeof(Student) * n);

        g_sort_key = key;
        g_sort_order = order;
        g_compare_count = 0;
        g_mem_current = 0;
        g_mem_peak = 0;

        sort_func(work, n);

        total_comp += g_compare_count;
        total_mem += g_mem_peak;
    }

    free(work);

    double avg_comp = (double)total_comp / repeat;
    double avg_mem = (double)total_mem / repeat;

    const char* key_name;
    switch (key) {
    case KEY_ID:     key_name = "ID"; break;
    case KEY_NAME:   key_name = "NAME"; break;
    case KEY_GENDER: key_name = "GENDER"; break;
    case KEY_SUM:    key_name = "SUM"; break;
    default:         key_name = "?"; break;
    }
    const char* ord_name = (order == ORDER_ASC) ? "ASC" : "DESC";

    printf("%-10s | key=%-6s | %4s | avg_comp=%15.2f | avg_mem=%10.2f bytes\n",
        sort_name, key_name, ord_name, avg_comp, avg_mem);
}

/* ===== 메인 ===== */

int main(void) {
    Student* students = NULL;
    int n = load_students(DATA_FILE, &students);
    if (n <= 0) {
        printf("No data loaded. Check CSV file.\n");
        return 0;
    }

    printf("Loaded %d students from %s\n\n", n, DATA_FILE);

    int dup_id = has_duplicate(students, n, KEY_ID);
    int dup_name = has_duplicate(students, n, KEY_NAME);
    int dup_gender = has_duplicate(students, n, KEY_GENDER);
    int dup_sum = has_duplicate(students, n, KEY_SUM);

    printf("Duplicate check:\n");
    printf("  ID     : %s\n", dup_id ? "YES" : "NO");
    printf("  NAME   : %s\n", dup_name ? "YES" : "NO");
    printf("  GENDER : %s\n", dup_gender ? "YES" : "NO");
    printf("  SUM    : %s\n\n", dup_sum ? "YES" : "NO");

    SortKey keys[] = { KEY_ID, KEY_NAME, KEY_GENDER, KEY_SUM };
    int num_keys = 4;
    SortOrder orders[] = { ORDER_ASC, ORDER_DESC };
    int num_orders = 2;

    for (int k = 0; k < num_keys; ++k) {
        SortKey key = keys[k];

        int dup = 0;
        if (key == KEY_ID) dup = dup_id;
        else if (key == KEY_NAME) dup = dup_name;
        else if (key == KEY_GENDER) dup = dup_gender;
        else if (key == KEY_SUM) dup = dup_sum;

        int allow_heap_tree = !dup; // 중복 있으면 Heap/Tree 스킵

        for (int o = 0; o < num_orders; ++o) {
            SortOrder order = orders[o];

            printf("============================================================\n");
            printf("Sorting by key=%d (%s), order=%s\n",
                key,
                (key == KEY_ID ? "ID" : key == KEY_NAME ? "NAME" : key == KEY_GENDER ? "GENDER" : "SUM"),
                (order == ORDER_ASC ? "ASC" : "DESC"));
            printf("============================================================\n");

            if (key == KEY_GENDER) {
                // Stable 정렬만 사용 (과제 조건)
                run_sort_experiment("Bubble", bubble_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Insertion", insertion_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Merge", merge_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Radix", radix_sort, students, n, key, order, REPEAT_COUNT);
                printf("Selection/Shell/Quick/Heap/Tree are skipped for GENDER (unstable).\n\n");
            }
            else {
                // 1~7 공통
                run_sort_experiment("Bubble", bubble_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Selection", selection_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Insertion", insertion_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Shell", shell_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Quick", quick_sort, students, n, key, order, REPEAT_COUNT);
                run_sort_experiment("Merge", merge_sort, students, n, key, order, REPEAT_COUNT);

                // 6: Heap
                if (allow_heap_tree) {
                    run_sort_experiment("Heap", heap_sort, students, n, key, order, REPEAT_COUNT);
                }
                else {
                    printf("Heap       | key has duplicates -> skipped (as required)\n");
                }

                // 7: Tree
                if (allow_heap_tree) {
                    run_sort_experiment("Tree", tree_sort, students, n, key, order, REPEAT_COUNT);
                }
                else {
                    printf("Tree       | key has duplicates -> skipped (as required)\n");
                }

                // 8: Radix (ID, SUM, GENDER만 사용 가능 / NAME은 스킵)
                if (key == KEY_ID || key == KEY_SUM) {
                    run_sort_experiment("Radix", radix_sort, students, n, key, order, REPEAT_COUNT);
                }
                else if (key == KEY_NAME) {
                    printf("Radix      | not applied to NAME (string) in this implementation.\n");
                }

                printf("\n");
            }
        }
    }

    free(students);
    return 0;
}
