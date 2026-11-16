#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALIVE '*'
#define DEAD  ' '
#define max(a, b) ((a) > (b) ? (a) : (b))

/* 
* Read all lines from text file, and store them in a dynamically 
* allocated array. 
* The count of lines is stored in the 'count' output parameter
* The caller is responsible for freeing the allocated memory.
*/
int** read_lines(FILE* txt, int* count, int* line_size){
    int** array = NULL;
    int i;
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
        if (line[line_length - 1] == '\n') {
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

        /* Increment line count */
        line_count++;
        temp_col = col;
    }

    /* Write output param */
    *count = line_count;
    *line_size = temp_col;

    /* Return to the start */
    rewind(txt);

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

int main(int argc, char *argv[]){

    int** array = NULL; /*2D array*/
    int** next_array = NULL;
    FILE* file   = NULL;
    const char* filename = NULL;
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
    if (argc == 5) {
        omp_set_num_threads(atoi(argv[4]));
    }

    /* Try opening the file. */
    file = fopen(filename, "rt");
    if (file == NULL) {
        printf("Can't open file %s.\n", filename);
        return 1;
    }

    /* Read lines from file */
    array = read_lines(file, &line_count, &line_size);
    next_array = read_lines(file, &line_count, &line_size);

    /* Find the number of columns */
    rows = line_count;
    cols = line_size;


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

            #pragma omp barrier

            #pragma omp for collapse(2) schedule(static)
            for(i = 0; i < rows; i++) {
                for(j = 0; j < cols; j++) {
                    array[i][j] = next_array[i][j];
                }
            }
        }
    }


    save_world(array, rows, cols, argv[3]);


    /* Cleanup */
    for (i = 0; i < line_count; i++) {
        free(array[i]);
    }
    for (int i = 0; i < rows; i++) {
        free(next_array[i]);
    }
    free(next_array);
    free(array);
    fclose(file);

    return 0;
}