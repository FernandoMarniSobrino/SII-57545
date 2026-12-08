// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoCliente.h"
#include "glut.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundoCliente::CMundoCliente()
{
	Init();
}

CMundoCliente::~CMundoCliente()
{
   munmap(datos,sizeof(DatosMemCompartida));
   close(fd_fifo);
   close(fd_mov);
  unlink("/tmp/fifo_teclas");
}

void CMundoCliente::InitGL()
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
void CMundoCliente::OnDraw()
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

void CMundoCliente::OnTimer(int value)
{	
	char buffer[1024];
	int n;

	n = read(fd_fifo, buffer, 200);
	if (n <= 0){
	datos->fin = 1;     // avisa al bot
		exit(0);
	}
	buffer[n] = '\0';

	sscanf(buffer, "%f %f %f %f %f %f %f %f %f %f %d %d",
		&esfera.centro.x, &esfera.centro.y,
		&jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
		&jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2,
		&puntos1, &puntos2);

		datos->esfera = esfera;
	datos->raqueta1 = jugador1;

	static int accion_anterior = 0;
	if (datos->accion == 1)        OnKeyboardDown('w', 0, 0);
	else if (datos->accion == -1)  OnKeyboardDown('s', 0, 0);
	else if (accion_anterior != 0) OnKeyboardDown('x', 0, 0);
	accion_anterior = datos->accion;
	 
}	

void CMundoCliente::OnKeyboardDown(unsigned char key, int x, int y)
{
	//switch(key)
	//{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	//case 's':jugador1.velocidad.y=-4;break;
	//case 'w':jugador1.velocidad.y=4;break;
	//case 'l':jugador2.velocidad.y=-4;break;
	//case 'o':jugador2.velocidad.y=4;break;
      
	//}
	
	char cad[10];
	sprintf(cad,"%c",key);
	write(fd_mov,cad,strlen(cad));
}

void CMundoCliente::Init()
{
	Plano p;
	char *direccion;
	int fd2;
	
    
    fd2=open("/tmp/tenisbot",O_RDWR|O_CREAT|O_TRUNC,0666);
    if (fd2 == -1)
	{
		perror("Error al abrir el archivo"); 
		
	}
  
    ftruncate(fd2,sizeof(DatosMemCompartida));
    direccion=(char*)mmap(NULL,sizeof(*datos),PROT_READ|PROT_WRITE,MAP_SHARED,fd2,0);
   if (direccion == MAP_FAILED)
	{
		perror("Error en la proyeccion mmap"); 
	
	}
    close(fd2);
    datos=(DatosMemCompartida*)direccion;
    datos->fin=0;
  // 1º: abrir fifo_sc para LEER (la crea el servidor; esto lo desbloquea)
	fd_fifo = open("/tmp/fifo_sc", O_RDONLY);
	if (fd_fifo < 0) perror("No puede abrirse fifo_sc");

	// 2º: crear fifo_teclas (la crea el cliente) y abrirla para ESCRIBIR
	unlink("/tmp/fifo_teclas");
	if (mkfifo("/tmp/fifo_teclas", 0600) < 0) perror("No puede crearse fifo_teclas");

	// Se bloquea hasta que el hilo del servidor la abra para leer
	fd_mov = open("/tmp/fifo_teclas", O_WRONLY);
	if (fd_mov < 0) perror("No puede abrirse fifo_teclas");
   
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
}
