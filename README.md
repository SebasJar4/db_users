# Demo de Gestor Academico (DGA)

## De que tráta
Haremos un programa. Este programa sera una aplicación como condor (la aplicación web donde podemos consultar notas y se lleva el control de temas academicos en la universidad). Esta sera una aplicación con interfaz de consola (cli). Esta aplicación será desarrollada en *C*

### Aplicación Condor UD
Esta es una aplicación de manejo de notas, materias, profesores y horarios... temas academicos de la universidad. El estudiante puede consultar sus notas y su informacion personal. Los profesores editaran y llenaran planilla, los administradores controlan el sistema

## Objetivo del Proyecto
Este proyecto busca la afianzación de los conocimientos "basicos" de programación y algoritmos, trata de datos, almacenamiento, recuperacion y su sistematización en la simulación de un caso real.

## Alcánce del proyecto
Nos limitaremos a hacer los usuarios de administrador, profesores y estudiantes, donde todos los usuarioes se identificaran por un código unico generado por el sistema e inmutable. En esta existiran 3 roles: 

### Roles de los usuarios

- 0 Administrator (Administrador)
- 1 Professor (Profesor)
- 2 Student (Estudiante)

~~~
typedef enum {
  Administrator = 0,
  Professor = 1,
  Studient = 2
} Rol;
~~~

El **estudiante** solo podra consultar su información cualquier dato que requiera tendra que pedir al administrador el cambio

El **profesor** podrá consultar sus estudiantes, su informacion personal y podra editar las notas de cada estudiante que tenga asignado por el administrador 

El **administrador** tendra los permisos de los anteriores, mas este podra editar y consultar toda la informacion de profesores, administradores y estudiantes, editar la tabla donde estaran los usuarios y contraseñas y editar la informacion de cada usuario a excepcion del codigo de estudiante ya que este lo agrega el sistema y de este depende la estructura de carpetas

### Datos de la db
Estos roles requeriran de tipos de datos como:

---
> ***Nota:*** 
>1. Los patrones estaran en el ***estandar POXI ERE*** (POXI CON EXPRESIONES REGULARES EXTENDIDAS) [^ibm-regex]
>2. ***Nota***: Los `string` / `char[x]` se manejaran a travéz de las librerias std junto con librerias porpias de input output de strings "dinamicos" junto con otras de comparación entre los mismos...

---
- **Code**: Como su nombre lo indica, será un código ***único*** generado por el sistema. Será un **string** / `char[10]`, `^[[:digit:]]{1,10}$`. Este se usara como identificador de usuarios.

- **Name**: Tipo de dato **string** / `char[30]`, `^[[:alpha:]]+( [[:alpha:]]+)*$`. Nombre que sera utilizador para los nombres y apellidos de los usuarios, incluso para el nombre de la Carrera o Matéria que cursara el estudiante. El límite de carácteres se validara por código *C*, **minimo se requeriran de 3 carácteres**.

- **Password**: Tipo de dato **string** / `char[20]`, este al ser un caso especial se haran 4 filtros y no solo uno, 3 serán *regex* y 1 manejo de logitud con *C*:
  1. Al menos una letra `[[:alpa:]]`
  2. Al menos un número `[[:digit:]]`
  3. Al menos un caracter especial `[!@#$%&_-]`
  4. Contraseña de a \[4-20\] carácteres `strlen(password) >=4 && strlen(password) <= 20

- **Id**: Tipo de dato que consistira en un `size_t`, manejando los id númericos dados por tablas "genericas" como la de los roles.

- **Grade**: Tipo de dato tipo `float` el cual ira de \[0-5\], este se usará con el fin de almacenar las notas del estudiante

- **Semester**: Tipo de dato que se usara para el semestre del estudiante, este sera de tipo `size_of` y se validara por medio de las funciones de scanf donde el numero no podra ser mayor a 20 semestres ya que cada codigo es de diferente carrera y posgrado seria una nueva.

### Vida de la información
La idea de este proyecto es que almacene la información en archivos y directorios con el fin de que esta no se pierda. El administrador será aquel que se encargue de hacer el *CRUD* (Create, Read, Update and Delete) completo sobre ella, el profesor el *RU* (Read and Update) en las notas de sus estudiantes y el estudiante el *R* (Read) de su informacion y la de sus notas.

### Distribucion de carpetas y archivos

Se penso en ua estructura jerarquica de la información

> Esta por definir si los archivos van a ser un volcado de memoria o que formato tendra la información, por lo pronto serán .bin

```
.
└── db
    ├── 0
    │   └── <code_user>.bin
    ├── 1
    │   └── <code_user>
    │       ├── user.bin
    │       └── students.bin
    ├── 2
    │   └── <code_user>
    │       ├── user.bin
    │       └── subject.bin
    └── users.bin
```

Los directorios salen de la carpeta db, el directorio 0, 1, 2 corresponden a el administrador, profesor y estudiante en ese mismo orden.

El archivo como tal que mapea todo el arbol de archivos sera users.bin, este contendra un `size_t` de la cantidad de usuarios registrados en las diferentes carpetas y archivos. Luego de ese numero hallaremos una `hast_table` (programada por nostros mimos sin libreria externa) que tendra como key el `Code` (**código ÚNICO**) de cada usuario con el value de una **`struct` de sesion** donde se encontrara su `Code`, `Password` y su `Rol`. ***Dependiendo del rol buscara el la carpeta y cargara segun el archivo una estructura u otra.*** 

~~~
typedef struct Users {
  Code code;
  Password password;
  Rol rol;
} Users;
~~~

>> Nota para sebastian del futuro. Aqui defina las structs que requerira, recuerde que pueden estar sujetas a cambios, mas guiese por las fotos que ya tiene en el cel que creo que ya paso al computador y las anexo al proyecto. Defina como distribuira los datos en las diferentes tablas, recuerde que aun no sabemos como sera la tabla hash y set ni como se volcaran los datos o seran en codificacion utf8 o unicode, el caso es que eso lo meditaremos con chagpt jajjaja

- El Administrador al no requerir tener tanta información almacenada guardara su **nombre** `Name` y su **apellido** `Name`.

~~~
typedef struct Administrator {
  Code code;
  Name name;
  Name last_name;
} Administrator;
~~~

- El Profesor tendrá dos archivos, uno de user y otro de `Students`:
  - **User**: Tendrá: Codigo `Code`, Nombre `Name`, Apellido `Name`. 

  ~~~
  typedef struct Professor {
    Code code;
    Name name;
    Name last_name;
  } Professor;
  ~~~
  
  - **Students**: Contendra un hash_map de cada estudiante que tenga a su cargo con solo su código como key para tener tiempo de busqueda de entre O(1)-(n)

- El **estudiante** tendrá dos archivos:
  - **User**: Este contendra los datos del estudiante:

  ~~~
  typedef struct Students {
    Code code;
    Name name;
    Name last_name;
    Name carrer;
    Semester semester;
  } 
  ~~~
  - **Materias**: Este contendra una hast_table con key del codigo de la materia y tendra este struct y el hash manejara el numero de materias

  ~~~
  typedef struct Subject {
    Code code;
    Name name;
    Grade grade;
  } Subject;
  ~~~
---

# Estructura del codigo fuente de carpetas del proyecto

Sera una estructura jerarquica donde habra un makefile maestro y el codigo propio del proyecto estaran en la "raiz", este tendra sus .c y .h "publicos", las librerias creadas se podran en lib, cual dara un .a maestro de las librerias compiladas estaticas, y el makefile maestro terminara de compilar la app y dejara en build.

~~~
./
│
├── Makefile
│
├── include/
│   └── app.h
│
├── src/
│   ├── main.c
│   └── app.c
│
├── build/
│
└── libs/
    │
    ├── Makefile
    │
    ├── build/
    │   └── master.a
    │
    ├── lib_x/
    │   ├── Makefile
    │   ├── include/
    │   │   └── x.h
    │   ├── src/
    │   │   ├── x1.h 
    │   │   ├── x1.c
    │   │   └── main.c
    │   └── build/
    │       ├── x.o
    │       └── libx.a
    │
    ├── lib_x2/
    │   ├── Makefile
    │   ├── include/
    │   ├── src/
    │   └── build/
    │
    └── lib_x3/
        ├── Makefile
        ├── include/
        ├── src/
        └── build/
~~~

# Referencias

[^ibm-regex]: IBM. *Regular Expressions*.
    Disponible en: https://www.ibm.com/docs/en/xl-c-and-cpp-aix/16.1.0?topic=reference-regular-expressions
    Consultado: 26/11/2026 [online].
