import json
import os

import unreal


DATA_TABLE_PATH = "/Game/_Nexon/DataTable/DT_EndlessStageData"

# 무한 모드에서 상대방이 자연스럽게 말하도록 유도하기 쉬운 일상 명사.
# 런타임 규칙에 맞춰 공백 없이 최대 3글자로만 구성한다.
WORDS = [
    # 음식 / 음료
    "사과", "포도", "딸기", "수박", "참외", "바나나", "복숭아", "레몬",
    "귤", "체리", "자두", "망고", "배", "감", "밤", "커피", "우유",
    "콜라", "주스", "물", "라면", "김밥", "치킨", "피자", "만두", "떡",
    "빵", "쿠키", "사탕", "초밥", "국수", "계란", "고기", "김치", "감자",
    "고구마", "소금", "설탕", "치즈", "밥", "죽", "카레", "햄버거",
    "팝콘", "두부", "호떡", "냉면", "과자", "꿀", "잼",

    # 동물
    "토끼", "사자", "호랑이", "코끼리", "강아지", "고양이", "원숭이",
    "기린", "판다", "펭귄", "곰", "여우", "늑대", "돼지", "소", "말",
    "닭", "오리", "상어", "고래", "문어", "낙지", "거북이", "개구리",
    "다람쥐", "독수리", "참새", "비둘기", "나비", "벌", "개미", "거미",

    # 사물 / 생활용품
    "우산", "안경", "시계", "모자", "가방", "연필", "지우개", "휴지",
    "거울", "의자", "침대", "책상", "신발", "양말", "수건", "비누",
    "칫솔", "치약", "컵", "접시", "숟가락", "젓가락", "가위", "열쇠",
    "지갑", "상자", "풍선", "촛불", "선풍기", "냉장고", "컴퓨터", "전화기",
    "카메라", "리모컨", "마스크", "베개", "이불", "인형", "공", "지도",
    "편지", "사진", "선물", "반지", "목걸이", "단추", "문", "창문",

    # 교통 / 장소
    "버스", "기차", "택시", "자전거", "자동차", "비행기", "지하철",
    "학교", "병원", "공원", "시장", "마트", "은행", "식당", "카페",
    "극장", "도서관", "놀이터", "수영장", "화장실", "교실", "집", "방",

    # 자연 / 날씨
    "바다", "산", "강", "하늘", "구름", "태양", "달", "별", "비", "눈",
    "바람", "꽃", "나무", "숲", "섬", "돌", "모래", "무지개", "번개",
    "파도", "불", "얼음", "호수",

    # 활동 / 문화 / 기타
    "축구", "야구", "농구", "수영", "영화", "음악", "노래", "춤", "그림",
    "책", "게임", "여행", "생일", "공부", "요리", "운동", "낚시", "캠핑",
    "봄", "여름", "가을", "겨울", "아침", "점심", "저녁", "오늘", "내일",
    "사랑", "친구", "가족", "엄마", "아빠", "아기", "꿈", "비밀", "약속",
]


def _export_table_to_json(data_table):
    result = unreal.DataTableFunctionLibrary.export_data_table_to_json_string(data_table)

    if isinstance(result, tuple):
        if len(result) != 2:
            raise RuntimeError("Unexpected DataTable JSON export result.")
        success, json_text = result
        if not success:
            raise RuntimeError("Failed to export the Endless Mode DataTable.")
        return json_text

    if isinstance(result, str):
        return result

    raise RuntimeError("Unsupported DataTable JSON export return type.")


def _validate_words():
    duplicates = []
    seen = set()

    for word in WORDS:
        if not word or word.strip() != word or len(word) > 3:
            raise RuntimeError(
                "Invalid endless word (must be non-empty, trimmed, and <= 3 letters): "
                + repr(word)
            )
        if word in seen:
            duplicates.append(word)
        seen.add(word)

    if duplicates:
        raise RuntimeError("Duplicate endless words: " + ", ".join(duplicates))


def apply_words():
    _validate_words()

    data_table = unreal.load_asset(DATA_TABLE_PATH)
    if data_table is None:
        raise RuntimeError("Could not load " + DATA_TABLE_PATH)

    original_json = _export_table_to_json(data_table)
    backup_path = os.path.join(
        unreal.Paths.project_saved_dir(),
        "DT_EndlessStageData_BeforeWords.json",
    )
    with open(backup_path, "w", encoding="utf-8") as backup_file:
        backup_file.write(original_json)

    rows = json.loads(original_json)
    if not isinstance(rows, list) or len(rows) != 1:
        raise RuntimeError(
            "DT_EndlessStageData must contain exactly one row; found "
            + str(len(rows) if isinstance(rows, list) else "an invalid JSON root")
        )

    # 다른 설정과 소프트 오브젝트 경로는 그대로 두고 Words만 교체한다.
    rows[0]["Words"] = WORDS
    updated_json = json.dumps(rows, ensure_ascii=False, separators=(",", ":"))

    fill_result = unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(
        data_table,
        updated_json,
    )
    if fill_result is False:
        raise RuntimeError("Failed to import the updated Endless Mode DataTable.")

    if not unreal.EditorAssetLibrary.save_loaded_asset(data_table):
        raise RuntimeError("Failed to save " + DATA_TABLE_PATH)

    # 저장된 에셋을 다시 읽어서 배열 길이를 검증한다.
    saved_rows = json.loads(_export_table_to_json(data_table))
    saved_words = saved_rows[0].get("Words", [])
    if saved_words != WORDS:
        raise RuntimeError("Saved Words array did not match the requested word list.")

    unreal.log(
        "[ApplyEndlessWords] Added {} unique words to {} (row: {}).".format(
            len(WORDS),
            DATA_TABLE_PATH,
            saved_rows[0].get("Name", "<unknown>"),
        )
    )


apply_words()
