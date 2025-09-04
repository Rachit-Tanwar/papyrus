#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // defines constants like STDIN_FILENO
#include <termios.h> // terminal i/o interfaces
#include <errno.h>
#include <ctype.h>

// defines
#define CTRL_KEY(k) ((k) & 0x1f)

// data

struct termios orig_termios;

// terminal section

void die(const char *s){
  write(STDOUT_FILENO, "\x1b[2J", 4); 
  write(STDOUT_FILENO, "\x1b[H", 3);

  perror(s);
  exit(1);
}

void disableRawMode(){
  if(tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios) == -1){
    die("tcsetattr");
  }
}

void enableRawMode(){
  if(tcgetattr(STDIN_FILENO, &orig_termios) == -1){ // read current terminal attributes to struct raw
    atexit(disableRawMode); // calls disableRawMode function automatically when program exits
  }

  struct termios raw = orig_termios;
  raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON); // disabling input flags
  raw.c_oflag &= ~(OPOST); // disa bling output processing
  raw.c_cflag |= (CS8);
  raw.c_lflag &= ~(ECHO | ICANON | ISIG); // disabling local flags
  // c_lflag = local flags;
  // c_iflag = input flag;
  // c_oflag = output flag;
  // c_cflag = control flag
  raw.c_cc[VMIN] = 0; // sets minimum number of bytes of input needed before read() can return
  raw.c_cc[VTIME] = 1; // sets maximum amount of time to wait before read() returns; set to 100 milliseconds

  if(tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1){ // set new terminal attributes, TCSAFLUSH specifies when to change the mode.
    die("tcsetattr");
  }
}

char editorReadKey(){
  int nread;
  char c;
  while ((nread = read(STDIN_FILENO, &c, 1)) != 1){
    if (nread == -1 && errno != EAGAIN){
      die("read");
    }
  }
  return c;
}

// output

void editorDrawRows(){
  int y = 0;
  for (y = 0; y<24; y++) {
    write(STDOUT_FILENO, "~\r\n", 3);
  }
}
void editorRefreshScreen(){
  write(STDOUT_FILENO, "\x1b[2J", 4); // writing 4 bytes of data at a time  
  write(STDOUT_FILENO, "\x1b[H", 3);

  editorDrawRows();
  write(STDOUT_FILENO, "\x1b[H", 3);
}

// input 

void editorProcessKeypress(){
  char c = editorReadKey();

  switch (c) {
    case CTRL_KEY('q'):
      write(STDOUT_FILENO, "\x1b[2J", 4); // writing 4 bytes of data at a time  
      write(STDOUT_FILENO, "\x1b[H", 3);
      exit(0);
      break;
  }
}

// init section

int main(){
  enableRawMode();

  while(1){
    editorRefreshScreen();
    editorProcessKeypress();
  }
  return 0;
}
