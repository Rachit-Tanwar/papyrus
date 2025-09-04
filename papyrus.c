#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // defines constants like STDIN_FILENO
#include <termios.h> // terminal i/o interfaces
#include <sys/ioctl.h>
#include <errno.h>
#include <ctype.h>

// defines section
#define CTRL_KEY(k) ((k) & 0x1f)

// data section
struct editorConfig {
  int screenrows;
  int screencols;
  struct termios orig_termios;
};

struct editorConfig E;

// terminal section

void die(const char *s){
  write(STDOUT_FILENO, "\x1b[2J", 4); 
  write(STDOUT_FILENO, "\x1b[H", 3);

  perror(s);
  exit(1);
}

void disableRawMode(){
  if(tcsetattr(STDIN_FILENO, TCSAFLUSH, &E.orig_termios) == -1){
    die("tcsetattr");
  }
}

void enableRawMode(){
  if(tcgetattr(STDIN_FILENO, &E.orig_termios) == -1){ // read current terminal attributes to struct raw
    atexit(disableRawMode); // calls disableRawMode function automatically when program exits
  }

  struct termios raw = E.orig_termios;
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

int getWindowSize(int *rows, int *cols){
  struct winsize ws;
  if(ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0){
    return -1;
  }
  else {
    *cols = ws.ws_col;
    *rows = ws.ws_row;
    return 0;
  }
}

// output section 

void editorDrawRows(){
  int y = 0;
  for (y = 0; y<E.screenrows; y++) {
    write(STDOUT_FILENO, "~\r\n", 3);
  }
}
void editorRefreshScreen(){
  write(STDOUT_FILENO, "\x1b[2J", 4); // writing 4 bytes of data at a time  
  write(STDOUT_FILENO, "\x1b[H", 3);

  editorDrawRows();
  write(STDOUT_FILENO, "\x1b[H", 3);
}

// input section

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

void initEditor(){
  if (getWindowSize(&E.screenrows, &E.screencols) == -1) {
    die("getWindowSize");
  }
}

int main(){
  enableRawMode();
  initEditor();

  while(1){
    editorRefreshScreen();
    editorProcessKeypress();
  }
  return 0;
}
