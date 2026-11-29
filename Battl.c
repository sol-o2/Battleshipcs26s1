#include <stdio.h>
#include <stdlib.h>
#include <time.h>


int html(){
    FILE *file = fopen("index.html", "w");
    if (file != NULL){
        printf("Failed to create file");
    }
    fputs("<!DOCTYPE HTML>\n", file);
    

}

int css(){

}

int js(){
    
}

int computerInit(){
    //setting the seed
    int seed = time(NULL);
    srand(seed);
    //setting the board for the computer;
    int ship[5][2] = {{1, 5}, {2, 4},{3, 3}, {4, 3}, {5, 2}};
    int orientation;
    // placing ships for the computer in the same order but randomized
    for (int i = 0; i<10;i++){
        orientation = 0;
        orientation = rand() % 4;
        // this ggives 0,1,2,3. we assign these as NSEW
        //placing logic 
        
    }
    
    
}

int PlayerInit(){
    // Board design, 10x10 board with 3 properties, what is present, section details and current status
    int board[10][10][2];
    // filling the board with water    
    for (int i = 0; i < 10; i++){
        for (int j = 0; j < 10; j++){
            for(int k = 0; i < 2; k++){
                board[i][j][k] = 0; // 0 for water
            }

        }
    }
    /*
    Aircraft carriers == 5; code 1
    Battleship == 4; code 2
    Cruiser == 3; code 3
    Submarine == 3; code 4
    Destroyer == 2; code 5
    */

}
