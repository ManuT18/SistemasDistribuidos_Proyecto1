struct entradas {
	int vectorA[200];
	int vectorB[200];
	opaque relleno[2496]; /*Completa el tamaño para llegar a 4096 bytes */
};

struct respuesta {
	int resultado[200];
	opaque relleno[1248]; /* Completa el tamaño para llegar a 2048 bytes */
};

program PROYECTO_PROG {
	version PROYECTO_VERS {
		respuesta SUMAR_VECTORES(entradas) = 1;
	} = 1;
} = 0x20000001;
