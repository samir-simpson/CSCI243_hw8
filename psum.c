/**
 * @file psum.c
 * @brief Sum standard-input integers in parallel using POSIX threads.
 *
 * @author Samir Simpson <ss9217@rit.edu>
 * @course CSCI243 Hw 8
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>


struct slice_data {
    const long *arr;
    size_t start;
    size_t stop;
    size_t  cnt;
    long sum;
};

void *run_sum(void *p);

/**
 * Main function that takes values from command line to then 
 * compute the sum in parallel using K threads.
 *
 * @param argc number of arguements 
 * @param argv[] command line inputs 
 *
 * @return 1 if fail, 0 otherwise
 */
int main(int argc, char *argv[]) {
    if (argc< 2) {
        fprintf(stderr, "usage: psum K\n");
        return 1;
    }

    char *endptr;
    long val = strtol(argv[1], &endptr, 10);
    if (argv[1][0] == '\0'|| *endptr != '\0' || val < 1) {
        val = 1;
    }
    size_t k =(size_t)val;
    long *nums= NULL;
    size_t n =0, cap = 0;
    long x;
    while (scanf("%ld", &x) == 1) {
        if (n >= cap) {
            size_t next_cap = (cap == 0) ? 16 : cap * 2;
            long *tmp = realloc(nums,  next_cap * sizeof(long));
            if (!tmp) {
                free(nums);
                return 1;
            }
            nums = tmp;
            cap = next_cap;
        }
        nums[n++] = x;
    }

    pthread_t *tids= malloc(k * sizeof(pthread_t));
    struct slice_data *slices = malloc(k *  sizeof(struct slice_data));
    if (!tids ||!slices) {
        free(nums);
        free(tids);
        free(slices);
        return 1;
    }

    size_t started= 0;
    for(size_t i = 0; i < k; i++) {
        slices[i].arr = nums;
        slices[i].start= (i * n)/ k;
        slices[i].stop = ((i + 1) * n) /k;
        if (pthread_create(&tids[i], NULL, run_sum, &slices[i])!= 0) {
            for(size_t j = 0; j <started; j++) {
                pthread_join(tids[j], NULL);
            }
            free(nums);
            free(tids);
            free(slices);
            return 1;
        }
        started++;
    }

    for (size_t i= 0; i < k; i++)
        pthread_join(tids[i], NULL);

    long tot =0 ;
    printf("threads: %zu\n", k);
    for (size_t i =0; i < k; i++) {
        printf("thread %zu: count %zu sum %ld\n",i, slices[i].cnt, slices[i].sum);
        tot += slices[i].sum;
    }
    printf("total: %ld\n", tot);

    free(nums);
    free(tids);
    free(slices);
    return 0;
}

/**
 * Sum the values of the slice and store its count and sum.
 *
 * @param p pointer to struct slice_data 
 * @return NULL when done
 */
void *run_sum(void *p) {
    struct slice_data *s = (struct slice_data *)p;
    long acc = 0;
    for (size_t i = s->start; i < s->stop; i++) {
        acc+= s->arr[i];
    }
    s->cnt =s->stop - s->start;
    s->sum= acc;
    return NULL;
}
