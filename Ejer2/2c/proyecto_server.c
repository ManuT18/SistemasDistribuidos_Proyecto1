#include "proyecto.h"
#include <string.h>

respuesta *
sumar_vectores_1_svc(entradas *argp, struct svc_req *rqstp)
{
	static respuesta result;

	memset(&result, 0, sizeof(result));
	
	for(int i = 0; i < 200; i++){
		result.resultado[i] = argp->vectorA[i] + argp->vectorB[i];
	}

	return &result;
}
