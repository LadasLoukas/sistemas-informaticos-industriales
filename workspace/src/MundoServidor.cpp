// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>
#include <signal.h>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
	Init();
	
}

CMundo::~CMundo()
{
  close(fifo_fd);
  pthread_mutex_lock(&mutex);
  for (size_t i=0; i < conexiones.size(); i++) {
    conexiones[i].Close();
  }
  pthread_mutex_unlock(&mutex);
  servidor.Close();
  }

void CMundo::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundo::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{	
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		char mensaje[150];
		sprintf(mensaje, "Jugador 2 marca 1 punto, lleva un total de %d puntos.\n", puntos2);
		write(fifo_fd, mensaje, strlen(mensaje)+1);
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		char mensaje[150];
		sprintf(mensaje, "Jugador 1 marca 1 punto, lleva un total de %d puntos.\n", puntos1);
		write(fifo_fd, mensaje, strlen(mensaje)+1);
	}
	
	char cad[200];
	sprintf(cad,"%f %f %f %f %f %f %f %f %f %f %d %d", esfera.centro.x,esfera.centro.y, jugador1.x1,jugador1.y1,jugador1.x2,jugador1.y2,jugador2.x1,jugador2.y1,jugador2.x2,jugador2.y2, puntos1, puntos2);
	pthread_mutex_lock(&mutex);
	for (size_t i=0; i<conexiones.size(); i++) {
	  conexiones[i].Send(cad, sizeof(cad));
	}  
        pthread_mutex_unlock(&mutex);
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}
}

struct DatosHilosCliente 
{
  CMundo* mundo;
  int indice;
};

void* hilo_conexiones(void* d)
{
  CMundo* p = (CMundo*) d;
  p->GestionaConexiones();
  return NULL;
}

void* hilo_comandos(void* d)
{
        DatosHilosCliente* datos = (DatosHilosCliente*) d;
        CMundo* p = datos->mundo;
        int indice = datos->indice;
        delete datos;
        p->RecibeComandosJugador(indice);
        return NULL;
}

void CMundo::GestionaConexiones()
{
    while (1) {
        Socket nuevo_cliente = servidor.Accept();

        char nombre[100];
        int n = nuevo_cliente.Receive(nombre, sizeof(nombre));
        if (n <= 0) {
            nuevo_cliente.Close();
            continue;
        }
        nombre[n < 100 ? n : 99] = '\0';

        pthread_mutex_lock(&mutex);
        conexiones.push_back(nuevo_cliente);
        nombres.push_back(std::string(nombre));
        int indice = (int)conexiones.size() - 1;
        pthread_mutex_unlock(&mutex);

        printf("Cliente %d conectado: %s\n", indice, nombre);

        DatosHilosCliente* datos = new DatosHilosCliente;
        datos->mundo = this;
        datos->indice = indice;
        pthread_t thid_cliente;
        pthread_create(&thid_cliente, NULL, hilo_comandos, datos);
        pthread_detach(thid_cliente);
    }
}    

void CMundo::RecibeComandosJugador(int indice)
{
    while (1) {
        pthread_mutex_lock(&mutex);
        if (indice >= (int)conexiones.size()) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        Socket cliente_actual = conexiones[indice];
        pthread_mutex_unlock(&mutex);

        char cad[100];
        int bytes = cliente_actual.Receive(cad, sizeof(cad));
        if (bytes <= 0) {
            pthread_mutex_lock(&mutex);
            conexiones[indice].Close();
            conexiones[indice] = cliente_actual;
            pthread_mutex_unlock(&mutex);
            break;
        }

        unsigned char key;
        sscanf(cad, "%c", &key);
        if (indice == 0) {
            if (key == 's') jugador1.velocidad.y = -4;
            if (key == 'w') jugador1.velocidad.y = 4;
        } else if (indice == 1) {
            if (key == 's' || key == 'l') jugador2.velocidad.y = -4;
            if (key == 'w' || key == 'o') jugador2.velocidad.y = 4;
        }
    }
}

void CMundo::Init()
{
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;
	
	if((fifo_fd = open("fifo_tenis", O_WRONLY)) < 0) {
	  perror("No puede abrirse el FIFO");
	  exit(1);
        } 
        
        signal(SIGPIPE, SIG_IGN);
        pthread_mutex_init(&mutex, NULL);
        
        char ip[] = "127.0.0.1";
        int port = 5000;
        if (servidor.InitServer(ip, port) <0) {
          printf("Error al iniciar el servidor socket\n");
          exit(1);
        }
        
        pthread_create(&thid1, NULL, hilo_conexiones, this);
}
