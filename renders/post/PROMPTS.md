# Рендеры под постобработку для английской презентации

Базовые картинки лежат в этой папке. Их делает скрипт `tools/render_post.py`.
Цвета подобраны как на фото обложки: белый матовый корпус и тёмное кашпо.
Каждую картинку прогоняйте через image-to-image (ИИ-генерацию по картинке) с промтом ниже.
Сила изменения — около 0.35–0.5, иначе ИИ «поплывёт» по форме и экрану.

Общая часть, которую стоит добавлять к каждому промту:

```
Keep the exact shape and proportions of the pot and the position of the screen. Keep the pixel-art face and icons on the screen exactly as they are, crisp and bright, as an emissive LCD. Matte white plastic with a subtle soft-touch texture, very fine 3D-print-free surface, soft studio lighting, product photography, 85 mm lens, sharp focus, no text, no logos, no watermark.
```

---

## 1. Слайд 3 «Meet Smart Pot.» — `P1_meet_3-4_sprava.png`

Сейчас здесь повторяется фото с обложки. Нужен тот же горшок с растением, но с другой стороны.

```
Photorealistic product shot of a smart plant pot, three-quarter view from the right. White barrel-shaped pot with a small screen on a raised front panel, a lush green indoor plant (Rhapis / bamboo palm) growing from a black inner planter filled with light clay pebbles. Isolated on a pure black background (#0B0B0D), soft rim light on the edges, gentle reflection under the pot.
```

Фон нужен чёрный: слайд тёмный. Если у генератора есть прозрачный фон — ещё лучше.

## 2. Слайд 5 «Small parts. Big job.» — `P2_hardware_raznesennyi.png`

Это разнесённый вид. Он заменит текущий 3D-рендер справа от таблицы.

```
Photorealistic exploded-view product photo of a smart plant pot, parts floating vertically and aligned: black inner planter on top, white matte pot body with a small screen in the middle, a thin green shelf disc, and at the bottom a dark base plate with standoffs and a small blue water pump. Clean light grey seamless studio background (#F5F5F7), soft shadows, Apple-style hardware photography.
```

## 3. Слайд 8 «Built to be printed.» (левая картинка) — `P3_design_razrez.png`

```
Photorealistic cutaway product render of a smart plant pot cut in half, showing the inside: black inner planter, a small display behind the front window, a green shelf and a blue mini water pump on the base. Clean cut edges in matte white plastic, studio lighting, pure black background (#0B0B0D), technical yet premium look.
```

## 4. Слайд 8 (правая картинка) — `P4_moods_ekran_makro.png`

Это макро экрана. Оно заменит вид спереди.

```
Macro photograph of the small display on a white matte plant pot, slight low angle. The screen shows a pixel-art smiling face, a cloud with sun and "-3°". Shallow depth of field, the pot edge softly blurred, the screen glowing and crisp, black background, cinematic soft light.
```

## 5. Слайд 15 «Thank you.» — `P5_end_speredi.png`

Это «живое» фото. Сверху оставлено место под растение.

```
Lifestyle photo of the same white smart plant pot with a lush green indoor plant, front view, standing on a light oak desk near a window at dusk, warm ambient light, cozy minimal interior softly blurred in the background, the small screen glowing with a pixel-art face. Calm, premium, Apple keynote mood.
```

Фон здесь не прозрачный. Для чёрного слайда лучше вечерний, тёмный интерьер.

## 6. (Опционально) Слайд 2 «Plants don’t die of disease…»

Базового рендера здесь нет: картинка генерируется с нуля.

```
Minimal studio photo of a wilted, drooping houseplant in a plain white ceramic pot, dry cracked soil, a few fallen yellow leaves, light grey seamless background (#F5F5F7), soft daylight, lots of empty space on the left, melancholic but clean.
```

---

Готовые картинки присылайте как есть. Я вставлю их на эти слайды.
