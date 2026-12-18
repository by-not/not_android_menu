# Cambios en not_android_menu

Versión anterior [7a5ba17](https://github.com/by-not/not_android_menu/tree/7a5ba17fd1177254b52fc658b862e6f89b5b5ce9). [Comparar con main](https://github.com/by-not/not_android_menu/compare/7a5ba17fd1177254b52fc658b862e6f89b5b5ce9...main).

- Reabrir el panel activo conserva los valores y recupera el cursor sin volver a crear los elementos.
- Cerrar un panel distinto del activo devuelve falso. El estado se limpia antes de cancelar la selección para evitar cierres repetidos.
- El soporte para argumentos de formato y callbacks base de YSI se puede activar por separado.

## Migración y prueba

Revisa los setters con argumentos adicionales y elige la configuración de formato correspondiente. Abre el selector, cambia al editor e intenta cerrar el selector anterior. El editor debe seguir respondiendo. Cancela y vuelve a abrirlo tanto en móvil como en PC.
