#include  <stdio.h>
#include  <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64
#define MAX_BG_PROCESS 64 

int bg_process[MAX_BG_PROCESS];
int bg_count = 0 ; 
int fg_gid = -1;   // PID of the foreground process

void sigint_handler(int signo) {
	if (fg_gid > 0) {
		kill(-fg_gid , SIGINT);
	}
}

char **tokenize(char *line)
{
  char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
  char *token = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));
  int i, tokenIndex = 0, tokenNo = 0;

  for(i =0; i < strlen(line); i++){

    char readChar = line[i];

    if (readChar == ' ' || readChar == '\n' || readChar == '\t'){
      token[tokenIndex] = '\0';
      if (tokenIndex != 0){
	tokens[tokenNo] = (char*)malloc(MAX_TOKEN_SIZE*sizeof(char));
	strcpy(tokens[tokenNo++], token);
	tokenIndex = 0; 
      }
    } else {
      token[tokenIndex++] = readChar;
    }
  }
 
  free(token);
  tokens[tokenNo] = NULL ;
  return tokens;
}



int main(int argc, char* argv[]) {
	char  line[MAX_INPUT_SIZE];            
	char  **tokens;              
	int i;

	
	while(1) {			
		// Taking the input. 

		signal(SIGINT , sigint_handler); 


		bzero(line, sizeof(line));

		char cwd[256];  
		if (getcwd(cwd , sizeof(cwd)) != NULL) {  // This gets the current working directory. 
			printf("%s $",cwd);
		}else {
			perror("getcwd failed.");
			printf("$");
		}
		
		scanf("%[^\n]", line);
		getchar();

		int bg_child;
		while ((bg_child = waitpid(-1 , NULL , WNOHANG)) > 0 ) {
			printf("\nShell: Background process %d finished\n",bg_child);

			for (int j = 0 ; j < bg_count ; j++) {  // Removing the entry of background process from array. 
				if (bg_child == bg_process[j]) {
					for (int k = j ; k < bg_count - 1 ; k++) {
						bg_process[k] = bg_process[k+1];
					}
					bg_count--;
					break;	
				}
			}
		}

		

		line[strlen(line)] = '\n'; 
		tokens = tokenize(line);

		if (tokens[0] == NULL) {  // This to resolve the empty command issue. 
			continue;
		}

		if (strcmp(tokens[0] , "exit") == 0) {  
			for (int j = 0 ; j < bg_count ; j++) { // Killing all the BG processes on exit. 
				if (kill(bg_process[j] , SIGTERM) == 0) {
					printf("Killed background process %d\n",bg_process[j]); 
				}
			}

			// Freeing the allocated memory.	
			for(i=0;tokens[i]!=NULL;i++){
				free(tokens[i]);
			}
			free(tokens); 

			exit(0); 

		}
		
		if (strcmp(tokens[0] , "cd") == 0) {
			if (tokens[1] == NULL) {
				fprintf(stderr , "missing arugments\n");
			} else if (tokens[2] != NULL) {
				fprintf(stderr , "too many arguments\n");
			} else {
				if (chdir(tokens[1]) != 0) {
					fprintf(stderr , "cd failed.\n");
				} 
			}
		} else {
			int background = 0; 
			for (i = 0 ; tokens[i] != NULL ; i++); 
			if (strcmp(tokens[i-1] , "&") == 0) {  // This identifies whether command is background or foreground. 
				background = 1;
				tokens[i-1] = NULL;
			}
			int id = fork(); 
			if (id < 0) {
				printf("fork failed!");
				exit(1);
			} else if (id == 0) {
				if (setpgid(0 , 0) == -1) {
					printf("setpgid error");
					exit(1);
				}
				execvp(tokens[0] , tokens); 
				perror("execvp failed!");
				exit(1); 
			} else {
				setpgid(id , id);
				if (background == 0) {
					fg_gid = id; 
					int status;
					wait(&status); 
					
					if (WIFEXITED(status)) {
						int exitCode = WEXITSTATUS(status); 
						if (exitCode == 1)
						printf("Exitstatus : %d\n",exitCode);
					}
					fg_gid = -1; 
				} else {
					bg_process[bg_count++] = id;
					printf("Background Process Started PID : %d\n" , id);
				}
				
			}
		}
       
		// Freeing the allocated memory.	
		for(i=0;tokens[i]!=NULL;i++){
			free(tokens[i]);
		}
		free(tokens);

	}
	return 0;
}

/* 
	- Understanding signal() and sigaction() 
	- Understand about process group. 
	- understand about setpgid() which changes the process group. 
*/