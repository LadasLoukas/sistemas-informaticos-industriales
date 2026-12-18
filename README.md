# Sistemas Informáticos Industriales

![UPM](https://img.shields.io/badge/UPM-ETSIDI-red)
![Curso](https://img.shields.io/badge/Curso-2026--2027-blue)
![Lenguaje](https://img.shields.io/badge/C-Programming-00599C?logo=c)
![Linux](https://img.shields.io/badge/Linux-Ubuntu-E95420?logo=ubuntu)
![Git](https://img.shields.io/badge/Git-Version%20Control-F05032?logo=git)

Material docente de la asignatura **Sistemas Informáticos Industriales** de la **Escuela Técnica Superior de Ingeniería y Diseño Industrial (ETSIDI)** de la **Universidad Politécnica de Madrid (UPM)**.

---

## 📖 Descripción

Este repositorio contiene el material utilizado en las prácticas de la asignatura **Sistemas Informáticos Industriales**, incluyendo los guiones y el código de inicio.

El objetivo de la asignatura es introducir en el desarrollo de aplicaciones para sistemas informáticos industriales, haciendo especial énfasis en el uso del lenguaje C y del sistema operativo Linux.

---

## 📚 Wiki

La documentación detallada de cada una de las prácticas se encuentra en la Wiki del repositorio.

➡️ **Acceso a la Wiki:**  
https://github.com/raquelcedazo/sistemas-informaticos-industriales/wiki

---

## 🎓 Profesorado

Asignatura impartida por el **Departamento de Ingeniería Eléctrica, Electrónica, Automática y Física Aplicada** de la **Universidad Politécnica de Madrid**:

- **Raquel Cedazo** *(coordinadora de las prácticas)*
- **David Álvarez**
- **Imanol Izcara**

---

## 🤝 Contribuciones

Este repositorio tiene finalidad exclusivamente docente.

Si detectas algún error o tienes alguna sugerencia de mejora, puedes comunicarlo al profesorado de la asignatura.


## Juego de Tenis (Práctica 5)

Esta es la versión del juego con sockets TCP y varios clientes.

### Cómo ejecutar

Dentro de la carpeta `workspace/build`, abro 4 terminales y ejecuto en este orden:

1. `./logger`
2. `./servidor`
3. `./cliente` (escribo un nombre)
4. `./cliente` (escribo otro nombre)

Si quiero jugar con el bot, abro solo un cliente y en la cuarta terminal ejecuto:

`./bot memoria_tenis`

Si todavía no está compilado, antes hay que hacer `make` dentro de `workspace/build`.

### Cómo usar

- En el primer cliente uso `w` y `s` para mover la raqueta izquierda.
- En el segundo cliente uso `o` y `l` para mover la raqueta derecha (también funcionan `w` y `s`).
- Si cierro uno de los clientes, el servidor y el otro cliente siguen funcionando.
- También puedo controlar las dos raquetas desde la ventana del servidor.

### Qué hay en el código

- Uso sockets TCP (`127.0.0.1:5000`) con la clase `Socket` para conectar el servidor y los clientes (en vez de los FIFOs de antes).
- Para aceptar varios clientes a la vez, guardo las conexiones en un `std::vector<Socket>` y los nombres en un `std::vector<std::string>`.
- Uso threads (`pthread`): uno para aceptar clientes nuevos (`hilo_conexiones`) y otro para cada cliente que se conecta (`hilo_comandos`).
- Uso un `mutex` para que los threads no choquen al leer o escribir en el vector, y `signal(SIGPIPE, SIG_IGN)` para que el servidor no se cierre si un cliente se desconecta.
- El `logger` sigue usando el FIFO `fifo_tenis` y el `bot` la memoria compartida (`mmap` en `memoria_tenis`). Al iniciar el cliente pongo `datos_mem->accion = 0` para que no se quede guardada una acción vieja.
