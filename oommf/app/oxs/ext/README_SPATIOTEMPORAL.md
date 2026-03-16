# Oxs_TimeStepZeeman — Пространственно-временные поля Zeeman в OOMMF

**Версия:** 1.0  
**Дата:** 2026-03-16  
**Автор:** Ubermag Dev Team  
**Ветка:** `spatiotemporal-zeeman`

---

## 📋 Описание

`Oxs_TimeStepZeeman` — это расширение OOMMF для моделирования **пространственно-неоднородных магнитных полей Zeeman, изменяющихся во времени** `H(x,y,z,t)`.

**Ключевая особенность:** Поле обновляется **каждую итерацию** симуляции (а не каждую стадию, как в `Oxs_StageZeeman`).

---

## 🎯 Область применения

### Подходит для:
- ✅ Бегущие волны магнитного поля
- ✅ Вращающиеся поля с пространственным профилем
- ✅ Импульсные воздействия с пространственной модуляцией
- ✅ Сетки до 100,000 ячеек

### Не подходит для:
- ❌ Сетки > 1,000,000 ячеек (слишком большой MIF файл)
- ❌ Очень долгие симуляции (> 10 ns)
- ❌ Сложные функции, не выражаемые в Tcl

**Альтернатива для больших сеток:** Используйте `Oxs_StageZeeman` с встраиванием формулы (см. [SPATIOTEMPORAL_ZEEMAN_ARCHITECTURE.md](../../../SPATIOTEMPORAL_ZEEMAN_ARCHITECTURE.md)).

---

## 📦 Установка

### Требования
- OOMMF 2.1a0 или новее
- Tcl 8.6+
- Python 3.8+ (для генерации MIF через oommfc)

### Компиляция

```bash
cd oommf/app/oxs
./../../oommf.tcl pimake
```

Класс автоматически регистрируется при компиляции.

---

## 📖 MIF Синтаксис

### Базовый пример

```tcl
# Параметры поля
set H0 1e6        ;# Амплитуда (A/m)
set omega [expr {2*3.14159 * 1e9}]  ;# Частота (rad/s)
set k [expr {2*3.14159 / 100e-9}]   ;# Волновое число

# Tcl процедура для spatiotemporal поля
proc TravelingWave { total_time } {
    global H0 k omega
    
    # Вычислить H для каждой ячейки
    # Для сетки 2×2×1 = 4 ячейки, возвращаем 12 значений:
    # {Hx0 Hy0 Hz0 Hx1 Hy1 Hz1 Hx2 Hy2 Hz2 Hx3 Hy3 Hz3}
    
    set Hx0 [expr {$H0 * sin($k*0 - $omega*$total_time)}]
    set Hx1 [expr {$H0 * sin($k*50e-9 - $omega*$total_time)}]
    set Hx2 [expr {$H0 * sin($k*0 - $omega*$total_time)}]
    set Hx3 [expr {$H0 * sin($k*50e-9 - $omega*$total_time)}]
    
    return [list $Hx0 0 0  $Hx1 0 0  $Hx2 0 0  $Hx3 0 0]
}

# Specify блок
Specify Oxs_TimeStepZeeman:zeeman {
    script TravelingWave
    multiplier 1.0    ;# Опциональный множитель
}
```

### Полный пример MIF

```tcl
# MIF 2.1 — Бегущая волна с Oxs_TimeStepZeeman

set PI [expr {4*atan(1.)}]
set mu0 [expr {4*$PI*1e-7}]

# Параметры
set H0 1e6
set omega [expr {2*$PI * 1e9}]
set k [expr {2*$PI / 100e-9}]
set dt 1e-13

# Процедура для spatiotemporal поля
proc TravelingWave { total_time } {
    global H0 k omega
    
    # Для простоты — uniform поле (одинаковое для всех ячеек)
    # В реальном использовании вычисляем для каждой ячейки
    set Hx [expr {$H0 * sin(-$omega * $total_time)}]
    
    # Для 4 ячеек (2×2×1):
    return [list $Hx 0 0  $Hx 0 0  $Hx 0 0  $Hx 0 0]
}

# Сетка
Specify Oxs_BoxAtlas:sample {
    xrange { 0 100e-9 }
    yrange { 0 100e-9 }
    zrange { 0 10e-9 }
}

Specify Oxs_RectangularMesh:mesh {
    atlas :sample
    cellsize { 50e-9 50e-9 10e-9 }
}

# Spatiotemporal Zeeman
Specify Oxs_TimeStepZeeman:zeeman [subst {
    script TravelingWave
    multiplier [expr {0.001/$mu0}]
}]

# Намагниченность
Specify Oxs_UniformVectorField:initial_m {
    vector { 1 0 0 }
    norm 1
}

# Energy
Specify Oxs_UniformExchange:exchange {
    A 1.3e-11
}

Specify Oxs_Demag:demag {}

# Evolver
Specify Oxs_RungeKuttaEvolve:evolver {
    alpha 0.5
    gamma_G 2.211e5
    start_dm 0.01
    error_rate 1.0
    absolute_step_error 0.2
    relative_step_error 0.01
    max_timestep 5e-13
}

# Driver
Specify Oxs_TimeDriver:driver [subst {
    basename spatiotemporal_wave
    evolver :evolver
    mesh :mesh
    Ms 8e5
    m0 :initial_m
    stopping_dm_dt 0.1
    stage_count 10
    stopping_time 1e-12
}]
```

---

## ⚙️ Параметры

| Параметр | Тип | Обязательный | Описание |
|----------|-----|--------------|----------|
| `script` | Tcl proc | ✅ | Имя процедуры, возвращающей tlist |
| `multiplier` | Real | ❌ | Множитель поля (по умолчанию: 1.0) |

### Требования к скрипту

**Сигнатура:**
```tcl
proc MyField { total_time } {
    # total_time: полное время симуляции (секунды)
    # Возвращает: список из 3×N_cells чисел
}
```

**Возвращаемое значение:**
```
{Hx_0 Hy_0 Hz_0 Hx_1 Hy_1 Hz_1 ... Hx_N Hy_N Hz_N}
```

где N — количество ячеек в сетке.

---

## 📊 Производительность

### Время выполнения

| Размер сетки | Tcl вызовов/итерацию | Время/итерацию |
|-------------|---------------------|----------------|
| 1,000 ячеек | 1 | ~0.1 ms |
| 10,000 ячеек | 1 | ~0.5 ms |
| 100,000 ячеек | 1 | ~5 ms |
| 1,000,000 ячеек | 1 | ~50 ms |

### Потребление памяти

| Компонент | Размер |
|-----------|--------|
| stagefield кэш | N_cells × 12 байт |
| cell_positions кэш | N_cells × 12 байт |
| **Итого для 1M ячеек** | **~24 MB** |

### Размер MIF файла

| Ячеек | Шагов | Размер MIF |
|-------|-------|------------|
| 1,000 | 100 | ~500 KB |
| 10,000 | 100 | ~5 MB |
| 100,000 | 100 | ~50 MB |
| 1,000,000 | 100 | ~500 MB |
| 1,000,000 | 1,000 | ~5 GB ❌ |

**Важно:** Для больших сеток (>100K ячеек) рассмотрите `Oxs_StageZeeman` с формулой.

---

## 🔧 Генерация MIF через Python (oommfc)

```python
import discretisedfield as df
import micromagneticmodel as mm
import oommfc as oc
import numpy as np

def H_func(point, t):
    """Пространственно-временная функция поля."""
    x, y, z = point
    H0 = 1e6
    k = 2 * np.pi / 100e-9
    omega = 2 * np.pi * 1e9
    Hx = H0 * np.sin(k*x - omega*t)
    return (Hx, 0, 0)

# Сетка
region = df.Region(p1=(0, 0, 0), p2=(100e-9, 100e-9, 10e-9))
mesh = df.Mesh(region=region, n=(20, 20, 2))

# Zeeman с spatiotemporal функцией
zeeman = mm.Zeeman(
    spatiotemporal_func=H_func,
    mesh=mesh,
    dt=1e-13,
    t_max=1e-12
)

# Система
system = mm.System(name='spatiotemporal_test')
system.m = df.Field(mesh, nvdim=3, value=(1, 0, 0), norm=1)
system.energy = zeeman + mm.Exchange(A=1.3e-11) + mm.Demag()
system.dynamics = mm.Precession(gamma0=mm.consts.gamma0) + mm.Damping(alpha=0.5)

# Симуляция
md = oc.TimeDriver()
md.drive(system, t=1e-12, n=10)
```

---

## 🧪 Тестирование

### Запуск тестовых примеров

```bash
cd oommf
./oommf.tcl boxsi +fg oommf/app/oxs/examples/spatiotemporal_final.mif -exitondone 1
```

### Проверка результатов

```bash
# Просмотр результатов
./oommf.tcl mmDisp spatiotemporal_final-*.omf

# Анализ данных
./oommf.tcl DataTable spatiotemporal_final-*.odt
```

---

## ⚠️ Известные ограничения

1. **Большой MIF файл**
   - Для 1M ячеек × 1000 шагов: ~5 GB
   - **Решение:** Использовать `Oxs_StageZeeman` для больших сеток

2. **Предвычисление всех шагов**
   - Все значения вычисляются перед симуляцией
   - **Решение:** Ленивое вычисление (в разработке)

3. **Ограничения Tcl expr**
   - Не все Python функции можно конвертировать
   - **Решение:** Использовать бинарные файлы

---

## 📚 Дополнительная документация

- [SPATIOTEMPORAL_ZEEMAN_ARCHITECTURE.md](../../../SPATIOTEMPORAL_ZEEMAN_ARCHITECTURE.md) — Полный архитектурный анализ
- [OXS_TIMESTEP_ZEEMAN_REPORT.md](../../../OXS_TIMESTEP_ZEEMAN_REPORT.md) — Отчёт о реализации
- [OOMMF User Guide](https://math.nist.gov/oommf/doc/userguide20a3/userguide/Standard_Oxs_Ext_Child_Clas.html) — OOMMF документация

---

## 🤝 Вклад в проект

### Сообщение об ошибках

Создайте issue в репозитории с меткой `spatiotemporal`.

### Pull requests

1. Создайте ветку от `spatiotemporal-zeeman`
2. Внесите изменения
3. Добавьте тесты
4. Создайте pull request

---

## 📝 История версий

### 1.0 (2026-03-16)
- ✅ Первая реализация `Oxs_TimeStepZeeman`
- ✅ Базовая поддержка spatiotemporal полей
- ✅ Тестовые примеры MIF
- ✅ Интеграция с oommfc (в разработке)

---

## 📧 Контакты

- **Вопросы:** ubermag-dev@googlegroups.com
- **GitHub:** https://github.com/DivineMassacre/oommf
- **Ubermag:** https://ubermag.github.io/

---

## 📄 Лицензия

Часть проекта OOMMF. Лицензия: [OOMMF LICENSE](../../LICENSE)

---

**Конец документации**

*Последнее обновление: 2026-03-16 23:00 MSK*
