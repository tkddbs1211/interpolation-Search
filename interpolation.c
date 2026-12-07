#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_STUDENTS 40000
#define NAME_LEN 32
#define MAX_M 2000
#define REPEAT 20000
#define BUILD_REPEAT 20000

typedef struct {
    int id;
    char name[NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    int total;
} Student;

typedef struct {
    int max_total;
    int start;
} IndexEntry;

Student students[MAX_STUDENTS];
int totals[MAX_STUDENTS];
IndexEntry index_table[MAX_M];
int student_count = 0;
int index_count = 0;
long long comparison_count = 0;
long long locate_count = 0;
long long probe_count = 0;
long long index_comp = 0;
long long inner_comp = 0;
volatile long long sink = 0;

int compare_value(int a, int b) {
    comparison_count++;
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

int load_csv(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) {
        return 0;
    }

    char line[256];
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL && student_count < MAX_STUDENTS) {
        Student s;
        char gender[8];
        if (sscanf(line, "%d,%31[^,],%7[^,],%d,%d,%d", &s.id, s.name, gender, &s.korean, &s.english, &s.math) == 6) {
            s.gender = gender[0];
            s.total = s.korean + s.english + s.math;
            students[student_count++] = s;
        }
    }

    fclose(fp);
    return 1;
}

void swap_student(Student arr[], int a, int b) {
    Student temp = arr[a];
    arr[a] = arr[b];
    arr[b] = temp;
}

int partition_first(Student arr[], int low, int high) {
    int pivot = arr[low].total;
    int i = low + 1;
    int j = high;

    while (1) {
        while (i <= j && arr[i].total <= pivot) {
            i++;
        }

        while (i <= j && arr[j].total >= pivot) {
            j--;
        }

        if (i <= j) {
            swap_student(arr, i, j);
            i++;
            j--;
        }
        else {
            break;
        }
    }

    swap_student(arr, low, j);
    return j;
}

int partition_median3(Student arr[], int low, int high) {
    int mid = low + (high - low) / 2;
    int idx1, idx2, med_idx;

    if (arr[low].total > arr[mid].total) {
        idx1 = mid;
        idx2 = low;
    }
    else {
        idx1 = low;
        idx2 = mid;
    }

    if (arr[idx2].total > arr[high].total) {
        if (arr[idx1].total > arr[high].total) {
            med_idx = idx1;
        }
        else {
            med_idx = high;
        }
    }
    else {
        med_idx = idx2;
    }

    swap_student(arr, low, med_idx);

    return partition_first(arr, low, high);
}

void quick_sort_median3(Student arr[], int low, int high) {
    if (low < high) {
        int pi = partition_median3(arr, low, high);
        quick_sort_median3(arr, low, pi - 1);
        quick_sort_median3(arr, pi + 1, high);
    }
}

int expand_range(int arr[], int n, int hit, int key, int* first, int* last) {
    int left = hit;
    while (left - 1 >= 0 && compare_value(arr[left - 1], key) == 0) {
        left--;
    }

    int right = hit;
    while (right + 1 < n && compare_value(arr[right + 1], key) == 0) {
        right++;
    }

    *first = left;
    *last = right;
    return right - left + 1;
}

int binary_search(int arr[], int n, int key, int* first, int* last) {
    int low = 0;
    int high = n - 1;
    int hit = -1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        probe_count++;
        int c = compare_value(arr[mid], key);
        if (c == 0) {
            hit = mid;
            break;
        }
        else if (c < 0) {
            low = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }

    locate_count += comparison_count;

    if (hit == -1) {
        *first = -1;
        *last = -1;
        return 0;
    }

    return expand_range(arr, n, hit, key, first, last);
}

int interpolation_search(int arr[], int n, int key, int* first, int* last) {
    int low = 0;
    int high = n - 1;
    int hit = -1;

    while (low <= high) {
        if (compare_value(key, arr[low]) < 0) break;
        if (compare_value(key, arr[high]) > 0) break;

        int pos;
        if (compare_value(arr[high], arr[low]) == 0) {
            pos = low;
        }
        else {
            pos = low + (int)((long long)(key - arr[low]) * (high - low) / (arr[high] - arr[low]));
        }

        probe_count++;
        int c = compare_value(arr[pos], key);
        if (c == 0) {
            hit = pos;
            break;
        }
        else if (c < 0) {
            low = pos + 1;
        }
        else {
            high = pos - 1;
        }
    }

    locate_count += comparison_count;

    if (hit == -1) {
        *first = -1;
        *last = -1;
        return 0;
    }

    return expand_range(arr, n, hit, key, first, last);
}

void build_index(int arr[], int n, int m) {
    int size = (n + m - 1) / m;
    index_count = 0;

    for (int start = 0; start < n; start += size) {
        int end = start + size - 1;
        if (end >= n) end = n - 1;
        index_table[index_count].max_total = arr[end];
        index_table[index_count].start = start;
        index_count++;
    }
}

int indexed_search(int arr[], int n, int key, int* first, int* last) {
    int seg = -1;

    for (int i = 0; i < index_count; i++) {
        if (compare_value(key, index_table[i].max_total) <= 0) {
            seg = i;
            break;
        }
    }

    index_comp += comparison_count;
    comparison_count = 0;

    *first = -1;
    *last = -1;

    if (seg == -1) {
        return 0;
    }

    for (int j = index_table[seg].start; j < n; j++) {
        int c = compare_value(arr[j], key);
        if (c < 0) {
            continue;
        }
        if (c == 0) {
            if (*first == -1) *first = j;
            *last = j;
        }
        else {
            break;
        }
    }

    inner_comp += comparison_count;

    if (*first == -1) {
        return 0;
    }
    return *last - *first + 1;
}

int main() {
    if (!load_csv("dataset_id_ascending_1_1.csv")) {
        printf("Cannot open CSV file.\n");
        return 1;
    }

    int n = student_count;
    quick_sort_median3(students, 0, n - 1);
    for (int i = 0; i < n; i++) totals[i] = students[i].total;

    for (int i = 0; i < n - 1; i++) {
        if (totals[i] > totals[i + 1]) {
            printf("Sort Error!\n");
            return 1;
        }
    }

    int keys[] = { 15, 30, 45, 60, 75, 90, 105, 120, 135, 150, 165, 180, 195, 210, 225, 240, 255, 270, 285,
                   2, 6, 10, 292, 294, 299 };
    int num_keys = sizeof(keys) / sizeof(keys[0]);
    int success_keys = 19;

    printf("Loaded Students : %d\n", n);
    printf("Total Range     : %d ~ %d\n", totals[0], totals[n - 1]);
    printf("Search Keys     : %d (Success %d, Fail %d)\n", num_keys, success_keys, num_keys - success_keys);
    printf("Repeat per Key  : %d\n\n", REPEAT);

    int bf[64], bl[64], ifst[64], ilst[64];
    long long b_comp[64], b_loc[64], i_comp[64], i_loc[64], b_probe[64], i_probe[64];
    int count_key[64];

    for (int k = 0; k < num_keys; k++) {
        comparison_count = 0;
        locate_count = 0;
        probe_count = 0;
        count_key[k] = binary_search(totals, n, keys[k], &bf[k], &bl[k]);
        b_comp[k] = comparison_count;
        b_loc[k] = locate_count;
        b_probe[k] = probe_count;

        comparison_count = 0;
        locate_count = 0;
        probe_count = 0;
        interpolation_search(totals, n, keys[k], &ifst[k], &ilst[k]);
        i_comp[k] = comparison_count;
        i_loc[k] = locate_count;
        i_probe[k] = probe_count;

        if (bf[k] != ifst[k] || bl[k] != ilst[k]) {
            printf("Error: Binary and Interpolation results differ for key %d\n", keys[k]);
        }
    }

    clock_t start, end;
    int f, l;

    start = clock();
    for (int r = 0; r < REPEAT; r++) {
        for (int k = 0; k < num_keys; k++) {
            sink += binary_search(totals, n, keys[k], &f, &l);
        }
    }
    end = clock();
    double b_time = (double)(end - start) * 1000000.0 / CLOCKS_PER_SEC / ((double)REPEAT * num_keys);

    start = clock();
    for (int r = 0; r < REPEAT; r++) {
        for (int k = 0; k < num_keys; k++) {
            sink += interpolation_search(totals, n, keys[k], &f, &l);
        }
    }
    end = clock();
    double i_time = (double)(end - start) * 1000000.0 / CLOCKS_PER_SEC / ((double)REPEAT * num_keys);

    long long b_sum = 0, i_sum = 0, b_loc_s = 0, i_loc_s = 0, b_loc_f = 0, i_loc_f = 0;
    long long b_pr_s = 0, i_pr_s = 0, b_pr_f = 0, i_pr_f = 0;
    for (int k = 0; k < num_keys; k++) {
        b_sum += b_comp[k];
        i_sum += i_comp[k];
        if (k < success_keys) {
            b_loc_s += b_loc[k];
            i_loc_s += i_loc[k];
            b_pr_s += b_probe[k];
            i_pr_s += i_probe[k];
        }
        else {
            b_loc_f += b_loc[k];
            i_loc_f += i_loc[k];
            b_pr_f += b_probe[k];
            i_pr_f += i_probe[k];
        }
    }
    int fail_keys = num_keys - success_keys;

    printf("[Experiment 1]\n");
    printf("Method                 Avg.Comparisons    Avg.Time(us)\n");
    printf("--------------------------------------------------------\n");
    printf("Binary Search          %-18.2f %-12.4f\n", (double)b_sum / num_keys, b_time);
    printf("Interpolation Search   %-18.2f %-12.4f\n\n", (double)i_sum / num_keys, i_time);

    printf("Locate Phase (before duplicate check)\n");
    printf("Method                 Success Comp   Success Probe   Fail Comp   Fail Probe\n");
    printf("------------------------------------------------------------------------------\n");
    printf("Binary Search          %-14.2f %-15.2f %-11.2f %-10.2f\n",
        (double)b_loc_s / success_keys, (double)b_pr_s / success_keys, (double)b_loc_f / fail_keys, (double)b_pr_f / fail_keys);
    printf("Interpolation Search   %-14.2f %-15.2f %-11.2f %-10.2f\n\n",
        (double)i_loc_s / success_keys, (double)i_pr_s / success_keys, (double)i_loc_f / fail_keys, (double)i_pr_f / fail_keys);

    printf("Key    Count    Binary(Probe/Locate/Total)    Interpolation(Probe/Locate/Total)\n");
    printf("--------------------------------------------------------------------------------\n");
    for (int k = 0; k < num_keys; k++) {
        printf("%-6d %-8d %4lld / %4lld / %-12lld %4lld / %4lld / %-12lld\n", keys[k], count_key[k],
            b_probe[k], b_loc[k], b_comp[k], i_probe[k], i_loc[k], i_comp[k]);
    }
    printf("\n");

    int m_values[] = { 5, 10, 20, 50, 100, 120, 140, 160, 180, 200, 250, 300, 400, 500, 1000 };
    int num_m = sizeof(m_values) / sizeof(m_values[0]);

    double best_comp = -1, best_time = -1;
    int best_m_comp = 0, best_m_time = 0;

    printf("[Experiment 2]\n");
    printf("Index Size (m)  Index Comp   Inner Comp   Avg.Comparisons   Avg.Time(us)   Build(us)\n");
    printf("--------------------------------------------------------------------------------------\n");

    for (int mi = 0; mi < num_m; mi++) {
        int m = m_values[mi];

        start = clock();
        for (int r = 0; r < BUILD_REPEAT; r++) {
            build_index(totals, n, m);
        }
        end = clock();
        double build_time = (double)(end - start) * 1000000.0 / CLOCKS_PER_SEC / BUILD_REPEAT;

        index_comp = 0;
        inner_comp = 0;
        for (int k = 0; k < num_keys; k++) {
            comparison_count = 0;
            indexed_search(totals, n, keys[k], &f, &l);
            if (f != bf[k] || l != bl[k]) {
                printf("Error: Indexed search result differs for key %d (m = %d)\n", keys[k], m);
            }
        }
        double avg_index = (double)index_comp / num_keys;
        double avg_inner = (double)inner_comp / num_keys;
        double avg_total = avg_index + avg_inner;

        start = clock();
        for (int r = 0; r < REPEAT; r++) {
            for (int k = 0; k < num_keys; k++) {
                comparison_count = 0;
                sink += indexed_search(totals, n, keys[k], &f, &l);
            }
        }
        end = clock();
        double s_time = (double)(end - start) * 1000000.0 / CLOCKS_PER_SEC / ((double)REPEAT * num_keys);

        printf("%-15d %-12.2f %-12.2f %-17.2f %-14.4f %-10.4f\n", m, avg_index, avg_inner, avg_total, s_time, build_time);

        if (best_comp < 0 || avg_total < best_comp) {
            best_comp = avg_total;
            best_m_comp = m;
        }
        if (best_time < 0 || s_time < best_time) {
            best_time = s_time;
            best_m_time = m;
        }
    }

    printf("\nBest Index Size : %d (Avg.Comparisons %.2f)\n", best_m_comp, best_comp);
    printf("Fastest Index Size : %d (Avg.Time %.4f us)\n", best_m_time, best_time);

    return 0;
}