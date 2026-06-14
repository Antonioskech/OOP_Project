# ImageLab

Конзолно C++ приложение за зареждане на NETpbm изображения (`.ppm`, `.pgm`, `.pbm`), задаване на поредици от филтри за всяко изображение и запазване на обработените резултати.

## Локална настройка

Този проект използва преносим Windows C++ toolchain в `tools/w64devkit`, така че не е нужна глобална инсталация на компилатор.

Компилиране:

```powershell
.\build.cmd
```

Стартиране:

```powershell
.\run.cmd
```

## Команди

Командите могат да се пишат със или без начално тире и не зависят от главни/малки букви.

```text
load <path> [more-paths...]
add-filter <image> <filter> [args...]
remove-filter <image> <filter-index>
show-filters <image>
show-all-filters
run <image>
run-all
save <image> [output-name]
quit
```

Поддържани филтри:

```text
blur
sharpen
negative
normalize
threshold <0-255>
sobel
sobel gray
sobel threshold <0-255>
```

`run`, `run-all` и `save` прилагат чакащата поредица от филтри, запазват резултата, обновяват изображението в паметта и изчистват приложената поредица.
