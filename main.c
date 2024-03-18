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
    char** read_lines(FILE* txt, int* count){
        char** array = NULL;
        int i;
        char line[1000000];
        int line_count;
        int line_length;

        /* Clear output parameter. */
        *count = 0;

        /* Get the count of lines in the file */
        line_count = 0;
        while(fgets(line, sizeof(line), txt)!= NULL){
            line_count++;
        }

        /* Move to the beginning of file */
        rewind(txt);

        /* Allocate an array of points to strings
        *  (one item per line) */
        array = malloc(line_count * sizeof(char *));
        if(array == NULL){
            return NULL;
        }

        /* Read each line from file and copy in the array */
        for(i = 0; i < line_count; i++){
            /* Read the current line */
            fgets(line, sizeof(line), txt);

            /* Remove the ending '\n' from the read line. */
            line_length = strlen(line);        
            line[line_length - 1] = '\0';
            line_length--; /* update line length */

            /* Allocate space to store a copy of the line */
            array[i] = malloc(line_length + 1);

            /* Copy the line into the newly allocated space */
            strcpy(array[i], line);
        }

        /* Write output param */
        *count = line_count;

        /* Return to the start */
        rewind(txt);

        /* Return the array of lines */
        return array;
    }

    /* Go through all and count the alive ones 
    *  and substract one because we don't want
    *  to count ourselves!
    */
    int countNeighbors(char** array, int x, int y, int cols, int rows){
        int i , j, sum, col, row;
        sum = 0;
        
        for(i = -1; i < 2; i++){
            for(j = -2; j < 3; j++){

                col = (x + i + cols) % cols;
                row = (y + j + rows) % rows;

                if (array[row][col] == ALIVE) {     
                    sum++;
                }

            }
        }

        return sum;
    }

    /* Save the final output */
    void save_world(char** world, int rows, int cols, char* filename) {
        FILE* file = fopen(filename, "w");
        if (file == NULL) {
            perror("Error opening file");
            return;
        }

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
            fprintf(file, "%c", world[i][j]);
            }
            fprintf(file, "\n");
        }

        fclose(file);
    }

    int main(int argc, char *argv[]){

        char** array = NULL; /*2D array*/
        char** next_array = NULL;
        FILE* file   = NULL;
        const char* filename = NULL;
        int i, j, neighbors, gen;
        int line_count;
        char cell, temp;
        int generations = atoi(argv[2]);

        /* Get filename from the command line. */
        if (argc != 4) {
            printf("Usage: %s <input_file> <generations> <output_file>\n", argv[0]);
            return 1;
        }   
        filename = argv[1];

        /* Try opening the file. */
        file = fopen(filename, "rt");
        if (file == NULL) {
            printf("Can't open file %s.\n", filename);
            return 1;
        }

        /* Read lines from file */
        array = read_lines(file, &line_count);
        next_array = read_lines(file, &line_count);

        /* Find all the cols*/
        int cols = 0;
        int rows = line_count;
        for (int i = 0; i < line_count; i++) {
            int current_line_length = strlen(array[i]); 
            if (current_line_length > cols) {
                cols = current_line_length;
            }
        }

        #pragma omp parallel default(shared)  num_threads(4) \
        shared(array,next_array,neighbors) private(gen,i,j)
        {
            for(gen = 0; gen < generations; gen++) {
                #pragma omp for collapse(2) schedule(static)
                for(i = 0; i < rows; i++) {
                    for(j = 0; j < cols; j++) {
                        int cell = array[i][j];
                        int neighbors = countNeighbors(array, i, j, cols, rows);

                        if(cell == DEAD && neighbors == 3) {
                            next_array[i][j] = ALIVE;
                        }
                        else if(cell == ALIVE && (neighbors < 2 || neighbors > 3)) {
                            next_array[i][j] = DEAD;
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


        save_world(next_array, rows, cols, argv[3]);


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