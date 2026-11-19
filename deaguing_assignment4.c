/*
citaiton: 
sample parser,
Exploration: Process API - Monitoring Child Processes:
https://canvas.oregonstate.edu/courses/2061291/pages/exploration-process-api-monitoring-child-processes?module_item_id=27075868
Exploration: Processes and I/O
https://canvas.oregonstate.edu/courses/2061291/pages/exploration-processes-and-i-slash-o?module_item_id=27075877
Exploration: Signal Handling API
https://canvas.oregonstate.edu/courses/2061291/pages/exploration-signal-handling-api?module_item_id=27075876
*/

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h> 
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>

#define INPUT_LENGTH 2048
#define MAX_ARGS 512

// global vars
int lastStatus = 0;
pid_t bckPid[512];
int bckCount; 
volatile sig_atomic_t foregroundOnly = 0;
sig_atomic_t modeMsgPend = 0;

struct command_line *parse_input();
void handle_SIGTSTP(int signo);
void printModeMsgPend();
void changeDir(struct command_line *input);
void getStatus(struct command_line *input);
void otherCommands(struct command_line *input);
void backgroundProcCheck();
void removePid(int curr);
void free_memory(struct command_line *input);
void exitShell();


struct command_line{
    char *argv[MAX_ARGS + 1];
    int argc;
    char *input_file;
    char *output_file;
    bool is_bg;
};

struct command_line *parse_input(){
    int is_valid = 1;
    while (is_valid == 1){
        char input[INPUT_LENGTH];
        struct command_line *curr_command = (struct command_line *) calloc(1,sizeof(struct command_line));
        backgroundProcCheck();
        // Get input
        printModeMsgPend();
        printf(": ");
        fflush(stdout);
        fgets(input, INPUT_LENGTH, stdin);
        if(input[0] == '#'){
            free(curr_command);
            continue;
        }else if(input[0] == '\n' ){
            free(curr_command);
            continue;
        }
        else{
            is_valid = 0;
            // Tokenize the input
            char *token = strtok(input, " \n");
            while(token){
                if(!strcmp(token,"<")){
                curr_command->input_file = strdup(strtok(NULL," \n"));
                } else if(!strcmp(token,">")){
                    curr_command->output_file = strdup(strtok(NULL," \n"));
                } else if(!strcmp(token,"&")){
                    curr_command->is_bg = true;
                } else{
                    curr_command->argv[curr_command->argc++] = strdup(token);
                }
                token=strtok(NULL," \n");
            }
            return curr_command;
        }
    }
}
int main(){
    struct command_line *curr_command;

    struct sigaction parent_SIGINT_act = {0};
        sigfillset(&parent_SIGINT_act.sa_mask);
        parent_SIGINT_act.sa_flags = 0;
        parent_SIGINT_act.sa_handler = SIG_IGN;
        sigaction(SIGINT, &parent_SIGINT_act, NULL);

    struct sigaction parent_SIGTSTP_act = {0};
        sigfillset(&parent_SIGTSTP_act.sa_mask);
        parent_SIGTSTP_act.sa_flags = 0;
        parent_SIGTSTP_act.sa_handler = handle_SIGTSTP;
        sigaction(SIGTSTP, &parent_SIGTSTP_act, NULL);

    while(true){
        curr_command = parse_input();

        if(!strcmp(curr_command->argv[0], "cd")){
            changeDir(curr_command);
            free_memory(curr_command);
        }else if(!strcmp(curr_command->argv[0], "status")){
            getStatus(curr_command);
            free_memory(curr_command);
        }else if(!strcmp(curr_command->argv[0], "exit")){  
            free_memory(curr_command); 
            exitShell();
        }else{
            otherCommands(curr_command);
            free_memory(curr_command);
        }
        
    }
    return EXIT_SUCCESS;
}


void handle_SIGTSTP(int signo){
    foregroundOnly = !foregroundOnly;

    modeMsgPend = 1;
}

void printModeMsgPend(){
    char *enterMsg = "Entering foreground-only mode (& is now ignored)\n";
    char *exitMsg = "Exiting foreground-only mode\n";

    if(modeMsgPend == 1){
        if(foregroundOnly == 1){
            write(STDOUT_FILENO, enterMsg, strlen(enterMsg));
        }else{
            write(STDOUT_FILENO, exitMsg, strlen(exitMsg));
        }
    }

    modeMsgPend = 0;
}

void changeDir(struct command_line *input){
    int dirFound;  // var saves int to check if chdir returns 0 (success) or -1(unsuccesful)
    char *homeVal;

    if(input->argc == 2){
        dirFound = chdir(input->argv[1]);
    }else if(input->argc == 1){
        homeVal = getenv("HOME");
        if(homeVal != NULL){
            dirFound = chdir(homeVal);
            
        }else{
            perror("Directory not found");
            return;
        }
    }else{
        fprintf(stderr, "Enter only one directory");
        return;
    }
    if(dirFound != 0){
        perror("Directory not found");
    }
    return;
}


void getStatus(struct command_line *input){

    if (WIFEXITED(lastStatus)) {
            printf("exit value %d\n", WEXITSTATUS(lastStatus));
        
    }else if (WIFSIGNALED(lastStatus)) {
            printf("terminated by signal %d\n", WTERMSIG(lastStatus));
    }
    return;
    
}

void otherCommands(struct command_line *input){
    int   childStatus;
    pid_t childPid = fork();
    pid_t originalPid = childPid;
    int result;
    bool runInBckgnd;

     if(foregroundOnly == 1){
            runInBackground = 0;
        }else{
            runInBackground = input->is_bg;
        }

   if(childPid == -1){
        perror("error");
        return;
    }   
    if(childPid == 0){
        struct sigaction child_SIGINT_act = {0};
        sigfillset(&child_SIGINT_act.sa_mask);
        child_SIGINT_act.sa_flags = 0;

        if(runInBckgnd == true){
            child_SIGINT_act.sa_handler = SIG_IGN;
        }else{
            child_SIGINT_act.sa_handler = SIG_DFL;
        }

        sigaction(SIGINT, &child_SIGINT_act, NULL);

        struct sigaction child_SIGTSTP_act = {0};
        sigfillset(&child_SIGTSTP_act.sa_mask);
        child_SIGTSTP_act.sa_flags = 0;
        child_SIGTSTP_act.sa_handler = SIG_IGN;

        sigaction(SIGTSTP, &child_SIGTSTP_act, NULL);

        if(input->input_file != NULL){
            int sourceFD = open(input->input_file, O_RDONLY);
            if (sourceFD == -1){ 
                perror("cannot open"); 
                _exit(EXIT_FAILURE);
            }else{
                result = dup2(sourceFD, STDIN_FILENO);
                if (result == -1){ 
                    perror("source dup2()"); 
                    _exit(EXIT_FAILURE);
                }else{
                    close(sourceFD);
                }
            }
              //background execution
        }else if(runInBckgnd == true){
            int sourceFD = open("/dev/null", O_RDONLY);
            if (sourceFD == -1){ 
                perror("source open()"); 
                _exit(EXIT_FAILURE);
            }else{
                result = dup2(sourceFD, STDIN_FILENO);
                if (result == -1){ 
                    perror("source dup2()"); 
                    _exit(EXIT_FAILURE);
                }else{
                    close(sourceFD);
                }
            }
        }
        // output file
        if(input->output_file != NULL){
            int targetFD = open(input->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (targetFD == -1) { 
                perror("target open()"); 
                _exit(EXIT_FAILURE);
            }else{
                result = dup2(targetFD, STDOUT_FILENO);
                if (result == -1) { 
                perror("target dup2()"); 
                _exit(EXIT_FAILURE);
                }else{
                    close(targetFD);
                }
            }
            //background output
        }else if(runInBckgnd == true){
            int targetFD = open("/dev/null", O_WRONLY, 0644);
            if (targetFD == -1) { 
                perror("target open()"); 
                _exit(EXIT_FAILURE);
            }else{
                result = dup2(targetFD, STDOUT_FILENO);
                if (result == -1) { 
                perror("target dup2()"); 
                _exit(EXIT_FAILURE);
                }else{
                    close(targetFD);
                }
            }
        } 
        execvp(input->argv[0], input->argv);
        perror(input->argv[0]);
        _exit(EXIT_FAILURE);
    }

    if(input->is_bg == true){
        // printf("background pid is %d\n", childPid);
        bckPid[bckCount] = childPid;
        bckCount++; 

    }else{ 
        childPid = waitpid(childPid, &childStatus, 0);
        while(childPid == -1){
            if(errno != EINTR){
                perror("error");
                return;
            }else{
                childPid = waitpid(originalPid, &childStatus, 0);
            }
        }
        lastStatus = childStatus;
        printModeMsgPend();
    }
    return;
}
// checks for background processes
void backgroundProcCheck(){
    int   childStatus;
    pid_t checkPid;
    for(int i = 0; i < bckCount; i++){
        checkPid = waitpid(bckPid[i], &childStatus, WNOHANG);
        if(checkPid == -1){
            while(errno == EINTR && checkPid == -1){
                checkPid = waitpid(bckPid[i], &childStatus, WNOHANG);
                
            }
        }
        if(checkPid == -1){
            if(errno == ECHILD){ 
            removePid(i);
            i--;
            }else{
                perror("waitpid error");
            }
        }else if(checkPid > 0){
            if(WIFEXITED(childStatus)){
                printf("background pid %d is done: exit value %d\n", bckPid[i], WEXITSTATUS(childStatus));
            }else if(WIFSIGNALED(childStatus)){
                printf("background pid %d is done: terminated by signal %d\n", bckPid[i], WTERMSIG(childStatus));
            }
            removePid(i);
            i--;
        }
    }
}

//helper function to remove PID
void removePid(int curr){
    for(int i = curr; i < bckCount - 1; i++){
                bckPid[i] = bckPid[i+1];
    }
    bckCount--;
    return;
}

void free_memory(struct command_line *input){
    int i = 0;
    while(i < input->argc){
        free(input->argv[i]);
        i ++;
    }
    if(input->input_file != NULL){
        free(input->input_file);
    }
    if(input->output_file != NULL){
        free(input->output_file);
    }
    free(input);
}

void exitShell(){
    exit(EXIT_SUCCESS);
}