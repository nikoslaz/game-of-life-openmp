#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALIVE '*'
#define DEAD  ' '

/* 
* Read all lines from text file, and store them in a dynamically 
* allocated array. 
* The count of lines is stored in the 'count' output parameter
* The caller is responsible for freeing the allocated memory.
*/
int** read_lines(FILE* txt, int* count, int* line_size){
    int** array = NULL;
    char line[1000000];
    int line_count = 0;
    int line_length;
    int temp_col = 0;

    /* Clear output parameter. */
    *count = 0;

    /* Read each line from file and copy in the array */
    while(fgets(line, sizeof(line), txt) != NULL) {
        /* Print the current line for debugging */

        /* Remove the ending '\n' from the read line. */
        line_length = strlen(line);
        if (line_length > 0 && line[line_length - 1] == '\n') {
            line[line_length - 1] = '\0';
            line_length--; /* update line length */
        }

        /* Allocate space to store a copy of the line */
        array = realloc(array, (line_count + 1) * sizeof(int *));
        if (array == NULL) {
            // Handle allocation failure
            return NULL;
        }

        array[line_count] = malloc((line_length + 1) * sizeof(int));

        /* Copy the line into the newly allocated space, replacing '*' with 1 and ' ' with 0 */
        int col = 0;
        for (int j = 0; j < line_length; j++) {
            if (line[j] == ALIVE) {
                array[line_count][col] = 1;
                col++;
            } else if (line[j] == DEAD) {
                array[line_count][col] = 0;
                col++;
            }
        }

        /* Every row must have the same number of cells */
        if (line_count > 0 && col != temp_col) {
            fprintf(stderr, "Error: row %d has %d cells, expected %d.\n", line_count + 1, col, temp_col);
            exit(1);
        }

        /* Increment line count */
        line_count++;
        temp_col = col;
    }

    /* Write output param */
    *count = line_count;
    *line_size = temp_col;

    /* Return the array of lines */
    return array;
}

/* Go through all and count the alive ones
*  and substract one because we don't want
*  to count ourselves!
*  x is the row index and y is the column index (the world wraps around).
*/
int countNeighbors(int** array, int x, int y, int cols, int rows){
    int i , j, sum, col, row;
    sum = 0;

    for(i = -1; i < 2; i++){
        for(j = -1; j < 2; j++){

            row = (x + i + rows) % rows;
            col = (y + j + cols) % cols;

            sum += array[row][col];

        }
    }

    sum -= array[x][y];
    return sum;
}

/* Save the final output */
void save_world(int** world, int rows, int cols, char* filename) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        perror("Error opening file");
        return;
    }

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (j == 0) {
                if (world[i][j] == 1)
                    fprintf(file, "|*|");
                else
                    fprintf(file, "| |");
            } else {
                if (world[i][j] == 1)
                    fprintf(file, "*|");
                else
                    fprintf(file, " |");
            }
        }
        fprintf(file, "\n");
    }

    fclose(file);
}

/* Allocate a second grid with the same contents */
int** copy_world(int** world, int rows, int cols) {
    int** copy = malloc(rows * sizeof(int*));
    if (copy == NULL) {
        return NULL;
    }
    for (int i = 0; i < rows; i++) {
        copy[i] = malloc(cols * sizeof(int));
        if (copy[i] == NULL) {
            return NULL;
        }
        memcpy(copy[i], world[i], cols * sizeof(int));
    }
    return copy;
}

int main(int argc, char *argv[]){

    int** array = NULL; /*2D array*/
    int** next_array = NULL;
    FILE* file   = NULL;
    const char* filename = NULL;
    int** tmp = NULL;
    int i, j, neighbors, gen, cell, rows, cols;
    int line_count, line_size;
    int generations;

    /* Get filename from the command line. */
    if (argc != 4 && argc != 5) {
        printf("Usage: %s <input_file> <generations> <output_file> [threads]\n", argv[0]);
        return 1;
    }
    filename = argv[1];
    generations = atoi(argv[2]);
    if (generations < 0) {
        fprintf(stderr, "Error: generations must be >= 0.\n");
        return 1;
    }
    if (argc == 5) {
        int threads = atoi(argv[4]);
        if (threads < 1) {
            fprintf(stderr, "Error: threads must be >= 1.\n");
            return 1;
        }
        omp_set_num_threads(threads);
    }

    /* Try opening the file. */
    file = fopen(filename, "rt");
    if (file == NULL) {
        printf("Can't open file %s.\n", filename);
        return 1;
    }

    /* Read the world once, then make a second grid for the next generation */
    array = read_lines(file, &line_count, &line_size);
    rows = line_count;
    cols = line_size;
    if (array == NULL || rows == 0 || cols == 0) {
        fprintf(stderr, "Error: %s is empty or could not be read.\n", filename);
        return 1;
    }
    next_array = copy_world(array, rows, cols);
    if (next_array == NULL) {
        fprintf(stderr, "Error: out of memory.\n");
        return 1;
    }

    double start = omp_get_wtime();


    #pragma omp parallel default(shared) \
    shared(array,next_array) private(gen,i,j,cell,neighbors)
    {
        for(gen = 0; gen < generations; gen++) {
            #pragma omp for collapse(2) schedule(static)
            for(i = 0; i < rows; i++) {
                for(j = 0; j < cols; j++) {
                    cell = array[i][j];
                    neighbors = countNeighbors(array, i, j, cols, rows);

                    /* Cells are stored as 1 (alive) / 0 (dead), not as '*' / ' ' */
                    if(cell == 0 && neighbors == 3) {
                        next_array[i][j] = 1;
                    }
                    else if(cell == 1 && (neighbors < 2 || neighbors > 3)) {
                        next_array[i][j] = 0;
                    }
                    else {
                        next_array[i][j] = cell;
                    }
                }
            }

            /* The implicit barrier of the loop above guarantees that every cell is done.
               Swap the grids instead of copying: one thread swaps, the barrier of
               'single' makes the new pointers visible to all threads. */
            #pragma omp single
            {
                tmp = array;
                array = next_array;
                next_array = tmp;
            }
        }
    }

    double seconds = omp_get_wtime() - start;
    printf("%d x %d cells, %d generations, %d threads: %.3f s\n",
           rows, cols, generations, omp_get_max_threads(), seconds);


    save_world(array, rows, cols, argv[3]);


    /* Cleanup */
    for (i = 0; i < rows; i++) {
        free(array[i]);
        free(next_array[i]);
    }
    free(next_array);
    free(array);
    fclose(file);

    return 0;
}