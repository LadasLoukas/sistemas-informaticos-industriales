#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#include <iostream>

int main(int argc, char **argv) {
    int fd;
    char buffer[1024];
    const char *tenis_tube = "fifo_tenis";

    // borrar FIFO por si existiera previamente
    unlink(tenis_tube);

    /* crear el FIFO */
    if (mkfifo(tenis_tube, 0666)<0) {
        perror("No puede crearse el FIFO");
        return(1);
    }
    /* Abrir el FIFO */
    if ((fd = open(tenis_tube, O_RDONLY))<0) {
        perror("No puede abrirse el FIFO");
        return(1);
    }
    /* Leer de la FIFO */
    int i;
    while ((i = read(fd, buffer, sizeof(buffer)))>0) {
	// X5: Imprimir el texto en la pantalla
	printf("%s", buffer);
	
	fflush(stdout);
    }
    close(fd);
    unlink(tenis_tube);
    return(0);
}
