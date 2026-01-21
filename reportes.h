#ifndef REPORTES_H
#define REPORTES_H

/* MENÚS DE NAVEGACIÓN */
void menuReportes();

/* INFORMES ESTADÍSTICOS */
void reporteCitasPorMedico();
void reportePacientesFrecuentes();
void reporteMedicosMasDemanda();

/* UTILIDADES PARA EL SISTEMA */
void mostrarEspecialidadesDisponibles();
void obtenerNombreMedico(char *codigo, char *nombreDestino);

#endif
