# ImageProcessor

24비트 무압축 BMP 파일을 읽어 CLI에서 선택한 필터를 적용하고 결과를 BMP로 저장합니다. 제공된 `BmpParser`와 `ImageBuffer`를 바탕으로 C++17 표준 라이브러리만 사용했습니다.

## 빌드

Visual Studio 2022의 **C++를 사용한 데스크톱 개발** 워크로드가 필요합니다. [ImageProcessor.sln](ImageProcessor_Starter_v4/ImageProcessor.sln)을 열고 **Release | x64**로 빌드합니다. Developer PowerShell에서는 저장소 루트에서 다음 명령을 실행합니다.

```powershell
msbuild .\ImageProcessor_Starter_v4\ImageProcessor.sln /p:Configuration=Release /p:Platform=x64
Set-Location .\ImageProcessor_Starter_v4
New-Item -ItemType Directory -Path .\Output -Force | Out-Null
```

## 실행 예시

아래 명령은 `ImageProcessor_Starter_v4` 폴더에서 실행합니다.

```powershell
# 그레이스케일 변환
.\x64\Release\ImageProcessor.exe -i .\Resource\1_astronaut.bmp -o .\Output\gray.bmp -f grayscale

# 블러 후 임계값 128로 이진화
.\x64\Release\ImageProcessor.exe -i .\Resource\2_coffee.bmp -o .\Output\blur_threshold.bmp -f blur --threshold 128

# 그레이스케일, 블러, 이진화 순으로 적용
.\x64\Release\ImageProcessor.exe -i .\Resource\3_chelsea_cat.bmp -o .\Output\pipeline.bmp --pipeline "grayscale, blur, threshold:128"

# 크롭 및 리사이즈 후 좌우 반전하고 밝기 분포 출력
.\x64\Release\ImageProcessor.exe -i .\Resource\4_text_page.bmp -o .\Output\crop.bmp --pipeline "crop:20:20:200:140, resize:100:70, flip-horizontal, histogram"
```

`-i`와 `-o`의 전체 이름은 각각 `--input`과 `--output`입니다. `--filter`(`-f`)로 필터 하나를 선택하거나 `--pipeline`으로 여러 필터를 쉼표로 연결합니다. 파이프라인은 왼쪽부터 적용하고 마지막 결과를 저장합니다. `--threshold N`은 `-f threshold`의 임계값을 지정하거나, 다른 단일 필터 뒤에 이진화를 적용합니다.

## 구현 항목

| 필터 | 처리 방식 |
| --- | --- |
| `grayscale` | RGB 가중치 0.299, 0.587, 0.114를 적용하고 반올림한 값을 세 채널에 저장합니다. |
| `brightness:값`, `contrast:배율` | 밝기는 각 채널에 -255~255의 정수를 더합니다. 대비는 128을 중심으로 편차에 0 이상의 배율을 곱합니다. 결과는 0~255 범위로 제한합니다. |
| `threshold`, `threshold:값` | 밝기가 임계값 이상이면 흰색, 미만이면 검은색으로 변환합니다. 0~255의 정수를 받으며 기본값은 128입니다. |
| `blur`, `sharpen` | 3×3 평균 커널과 샤프닝 커널을 적용합니다. 이미지 바깥의 좌표는 가장 가까운 경계 픽셀에 대응합니다. |
| `histogram` | 현재 이미지의 밝기별 픽셀 수를 0~255까지 콘솔에 출력하고 픽셀은 그대로 전달합니다. |
| `crop:x:y:너비:높이`, `resize:너비:높이` | 크롭 좌표는 왼쪽 위를 (0, 0)으로 사용합니다. 리사이즈는 최근접 이웃 방식으로 동작합니다. |
| `flip-horizontal`, `flip-vertical` | BGR 채널 순서를 유지하며 좌우 또는 상하로 반전합니다. |

각 필터는 `FilterBase`를 상속합니다. 단일 필터와 파이프라인은 같은 필터 생성 및 적용 코드를 사용합니다. 지원되는 옵션은 `--help`에서 확인할 수 있습니다.

| 종료 코드 | 의미 |
| --- | --- |
| 0 | 성공 |
| 1 | 예상하지 못한 오류 |
| 2 | BMP 읽기 또는 쓰기 오류 |
| 3 | 필터 이름, 파라미터 또는 처리 범위 오류 |
| 4 | CLI 옵션 오류 |
