Shortest Job First Scheduling
=============================

**Autores:** Julieta Flores y Antonio Zarco  
**Curso:** Sistemas Operativos  

Módulo del kernel que crea `/proc/sjf_scheduler` y simula el algoritmo de planificación Shortest Job First, calculando tiempos de finalización, espera, y otras métricas a partir del tiempo de llegada y ejecución de procesos ingresados por el usuario.

# Algoritmo

Con el objetivo de minimizar el tiempo de espera promedio, el algoritmo selecciona de forma voraz el proceso disponible con menor tiempo de ejecución (*Burst Time*) en cada instante. 
Una vez que un proceso comienza su ejecución, se ejecuta hasta completarse.

En cada iteración se recorren todos los procesos que ya han llegado y que aún no han finalizado para elegir el de menor duración. 
Este mecanismo es análogo a la idea de *Selection Sort*, ya que en cada paso se busca el mínimo entre los elementos restantes.
Por ello, la complejidad en tiempo es cuadrática, $O(n^2)$.

# Ejecución

El script `run.sh` tiene los comandos para correr un ejemplo del módulo, solo hace falta otorgarle los permisos necesarios para su ejecución

``` shell
chmod +x run.sh
./run.sh
```

Ejemplo de salida:

``` shell
PID	AT	BT	CT	TAT	WT
1	0	6	6	6	0
2	2	8	17	15	7
3	4	3	9	5	2

Average Waiting Time: 3
Average Turnaround Time: 8
```

Notación:

- PID (Process ID). Identificador del proceso.
- AT (Arrival Time). Tiempo de llegada del proceso.
- BT (Burst Time). Tiempo de ejecución requerido por el proceso.
- CT (Completion Time). Tiempo en el que el proceso finaliza su ejecución.
- TAT (Turn Around Time). Tiempo total transcurrido desde que el proceso llega hasta que termina.
- WT (Waiting Time). Tiempo de espera del proceso.

---

En caso de insertar el módulo manualmente se deberá hacer lo siguiente:

1. Construir el módulo.

	``` shell
	make clean
	make
	```

2. Insertar el módulo.

	``` shell
	sudo insmod sjf_scheduler.ko
	```
	a. Verificar su inserción.
	```shell
	sudo dmesg | tail
	ls -l /proc/sjf_scheduler
	```
	
3. Añadir procesos con el formato `<Arrival time> <Burst Time>`.

	``` shell
	echo "0 6" > /proc/sjf_scheduler
	echo "2 8" > /proc/sjf_scheduler
	echo "4 3" > /proc/sjf_scheduler
	```

4. Ejecutar el algoritmo.


	``` shell
	cat /proc/sjf_scheduler
	```

5. Remover el módulo.

	``` shell
	sudo rmmod sjf_scheduler
	```
	a. Verificar su eliminación.
	```shell
	sudo dmesg | tail
	```

# Referencias

1. Silberschatz, A., Galvin, P. B., & Gagne, G. (2008). Chapter 2: Operating-system structures - Programming projects: Introduction to Linux kernel modules. En Operating systems concepts (10th ed.). John Wiley & Sons.
2. [Corbet, J. (2003). The seq_file Interface — The Linux Kernel  documentation.](https://docs.kernel.org/filesystems/seq_file.html)
3. [GeeksforGeeks. (2026, 7 enero). Shortest Job First or SJF CPU Scheduling.](https://www.geeksforgeeks.org/operating-systems/shortest-job-first-or-sjf-cpu-scheduling/)
