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

El archivo que mapea el arbol de datos sera `users.bin`. A nivel logico contiene
los usuarios registrados y su `Code` (**codigo unico**), `Password` y `Rol`.
La tabla hash se reconstruye en memoria al iniciar la aplicacion; el archivo
no contiene la representacion interna de la hash ni sus punteros. La ficha de
cada usuario se guardara posteriormente en la carpeta correspondiente a su
rol.

~~~
typedef struct Users {
  Code code;
  Password password;
  Rol rol;
} Users;
~~~

>> Nota para sebastian del futuro. Aqui defina las structs que requerira, recuerde que pueden estar sujetas a c ambios, mas guiese por las fotos que ya tiene en el cel que creo que ya paso al computador y las anexo al proyecto. Defina como distribuira los datos en las diferentes tablas, recuerde que aun no sabemos como sera la tabla hash y set ni como se volcaran los datos o seran en codificacion utf8 o unicode, el caso es que eso lo meditaremos con chagpt jajjaja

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

### Persistencia de los archivos
se haran en archivos .bin
#### hash_tables

![[./assets_de_planeacion/persistencia_hash_table]]

### Persistencia implementada para usuarios

La aplicacion crea la raiz `project/db/` y las carpetas `0`, `1` y `2` para
los datos que se agregaran posteriormente. Por ahora, el indice de acceso se
guarda en `project/db/users.bin` al cerrar la aplicacion y se recupera al
iniciarla.

El archivo de usuarios contiene la firma `DGAUSR1`, la version del formato
(32 bits), la cantidad de registros (64 bits) y, por cada usuario, `code`
(11 bytes), `password` (21 bytes) y el rol (32 bits). Los campos de texto se
guardan con terminacion nula y relleno. No se guardan punteros ni la
representacion interna de la tabla hash. La escritura usa un archivo temporal
y lo renombra al finalizar para no reemplazar un archivo valido con una
escritura parcial. La recuperacion valida el formato y los registros antes de
cargarlos. Los enteros usan el orden de bytes de la maquina local, por lo que
el archivo es para uso local y no se garantiza su intercambio entre
arquitecturas distintas.

La contraseña se conserva sin cifrar, como esta definido actualmente en el
modelo del proyecto; este formato es solo para el prototipo local y no es
apropiado para credenciales de produccion.

### Persistencia del perfil de administrador

El perfil del administrador se guarda en `project/db/0/<codigo>.bin`.
Contiene la firma `DGAADM1`, version (32 bits), codigo (11 bytes), nombre
(31 bytes) y apellido (21 bytes). Los textos se guardan con terminacion nula
y relleno; el perfil recuperado se valida antes de copiarse a memoria.

### Persistencia del perfil de profesor

El perfil del profesor se guarda en `project/db/1/<codigo>/user.bin`.
Contiene la firma `DGAPRF1`, version (32 bits), codigo (11 bytes), nombre
(31 bytes) y apellido (21 bytes). El archivo se escribe mediante un temporal
con permisos privados y se valida antes de recuperar los campos.

La lista de estudiantes asignados se guarda en
`project/db/1/<codigo>/students.bin`, con firma `DGAPST1`, version, cantidad y
una lista de codigos de 11 bytes. Al recuperar, cada codigo se resuelve a su
perfil de estudiante y se conserva en un hash en memoria. Las operaciones de
asignar y quitar estudiantes actualizan ese hash y persisten la lista en el
mismo momento; no requieren releer el archivo para cada consulta.

### Persistencia del perfil de estudiante

El perfil del estudiante se guarda en `project/db/2/<codigo>/user.bin`.
Contiene la firma `DGASTU1`, version (32 bits), codigo (11 bytes), nombre
(31 bytes), apellido (21 bytes), carrera (21 bytes) y semestre (64 bits).
Los campos de texto usan terminacion nula y relleno; el archivo se valida
antes de copiar los datos a la estructura en memoria. La escritura usa un
temporal con permisos privados y lo renombra al completarse.

### Persistencia de materias y notas

Las materias de un estudiante se guardan en
`project/db/2/<codigo>/subject.bin`. El archivo contiene la firma `DGASUB1`,
version del formato (32 bits), cantidad de materias (64 bits) y registros
fijos con codigo (11 bytes), nombre (31 bytes) y nota (`float`). No se vuelca
la tabla hash ni sus punteros: al recuperar, se validan todos los registros y
se reconstruye el hash en memoria. Una tabla destino debe estar vacia; si el
archivo aun no existe, la recuperacion termina correctamente y la tabla queda
vacia. Guardar usa un temporal y renombra el archivo cuando la escritura se
completa. Los enteros y el `float` usan la representacion local de la maquina,
por lo que el formato no garantiza intercambio entre arquitecturas.

### Inicio de sesion y acceso por rol

Al iniciar, la aplicacion recupera usuarios y solicita codigo y contraseña.
Las credenciales se verifican contra `users.bin`; tras tres intentos fallidos
se cierra el programa. Si la base esta vacia, se crea el administrador demo
con codigo `1` y contraseña `pass1234.`; si falta su perfil, se crea como
`Administrador Demo`.

Despues de autenticar, `Session` conserva el `User *` prestado de la tabla,
carga el perfil y prepara los datos del rol. La interfaz muestra el nombre del
perfil, pero el codigo sigue siendo la clave de autenticacion. El profesor
carga una vez en memoria sus estudiantes asignados; puede consultarlos, ver
sus materias y actualizar la nota de una materia existente. Cada cambio de
asignacion o nota se persiste inmediatamente. El estudiante carga sus propias
materias y puede consultar su perfil y notas, sin modificarlas. El menu de
administrador permite gestionar cuentas y asignar o quitar estudiantes a
profesores. Puede consultar la informacion completa de todas las cuentas o
buscar una por codigo, incluyendo los perfiles, las materias/notas de cada
estudiante y las asignaciones docentes. Tambien puede agregar o quitar
materias de un estudiante; al agregarlas se solicita su nota inicial entre 0
y 5. Cada rol dispone de una opcion para consultar su propia informacion.

Antes de confirmar una actualizacion, eliminacion, asignacion, cambio de nota o
modificacion de materias, la interfaz muestra la cuenta, estudiante, materia o
valor que se modificara. En la confirmacion de asignaciones se puede volver a
consultar la lista actual de estudiantes del profesor. Las contrasenas nunca se
muestran en las vistas ni en los resumenes de cambios. La entrada de
contraseña todavia se muestra en consola. Cada solicitud de codigo indica si
se refiere a una cuenta, un profesor, un estudiante o una materia. Las
excepciones de los menus esperan que se presione Enter antes de continuar.

>> Nota para sebastian del furuto, tenemos que ver como guardamos y almacenamos los datos de los otros archivos, ahora me enfocare en obtener el code, name, last, semestre, etc.. datos y menus de input

# Referencias

[^ibm-regex]: IBM. *Regular Expressions*.
    Disponible en: https://www.ibm.com/docs/en/xl-c-and-cpp-aix/16.1.0?topic=reference-regular-expressions
    Consultado: 26/11/2026 [online].
