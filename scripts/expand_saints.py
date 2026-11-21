"""Curated bilingual summaries; primary sources are linked, never scraped as quotations."""
from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]
VATICAN = 'https://www.vatican.va/'
DATA = [
    ('benedict-nursia', 'Benedict of Nursia', 'Biển Đức thành Nursia', 'c. 480–547',
     'Prayer, work and community', 'Cầu nguyện, lao động và cộng đoàn',
     'Benedict shaped Western monastic life through communities of prayer and work. His Rule describes a life of listening, hospitality and shared responsibility. Gregory the Great is an important early source, whose account also has a spiritual and literary purpose.',
     'Biển Đức góp phần định hình đời sống đan tu Tây phương. Luật dòng của ngài hướng đến lắng nghe, hiếu khách và trách nhiệm chung. Tác phẩm của Grêgôriô Cả là nguồn tư liệu sớm, đồng thời mang mục đích giáo huấn thiêng liêng.',
     'content/benedict-xvi/en/audiences/2008/documents/hf_ben-xvi_aud_20080409.html'),
    ('clare-assisi', 'Clare of Assisi', 'Clara Assisi', '1193–1253',
     'Courage and simplicity', 'Can đảm và đơn sơ',
     'Clare left a wealthy family to follow a life inspired by Francis of Assisi. At San Damiano she helped form a community of women centred on prayer and poverty. She wrote a Rule to preserve this way of life.',
     'Clara rời gia đình giàu có để chọn đời sống được gợi hứng từ Phanxicô Assisi. Tại San Damiano, ngài xây dựng cộng đoàn nữ tu sống cầu nguyện và nghèo khó, đồng thời viết Luật dòng nhằm gìn giữ linh đạo ấy.',
     'content/benedict-xvi/en/audiences/2010/documents/hf_ben-xvi_aud_20100915.html'),
    ('thomas-aquinas', 'Thomas Aquinas', 'Tôma Aquinô', 'c. 1225–1274',
     'Faith and reason', 'Đức tin và lý trí',
     'Thomas was a Dominican teacher and theologian. He studied with Albert the Great and taught in Paris. His writings include biblical commentaries and the Summa Theologiae; his work remains an important point of reference in Catholic theology.',
     'Tôma là tu sĩ Đa Minh, nhà giáo và nhà thần học. Ngài học với Albertô Cả và giảng dạy tại Paris. Các tác phẩm gồm chú giải Kinh Thánh và Tổng luận Thần học, tiếp tục có vị trí quan trọng trong thần học Công giáo.',
     'content/benedict-xvi/en/audiences/2010/documents/hf_ben-xvi_aud_20100602.html'),
    ('therese-lisieux', 'Thérèse of Lisieux', 'Têrêsa Hài Đồng Giêsu', '1873–1897',
     'Love in ordinary life', 'Yêu thương trong đời thường',
     'Thérèse entered the Carmel of Lisieux at fifteen. Her short life was rooted in prayer and community responsibilities. Her autobiographical writings describe a path of trust and love through small daily acts.',
     'Têrêsa vào Dòng Cát Minh tại Lisieux lúc mười lăm tuổi. Cuộc đời ngắn ngủi của ngài gắn với cầu nguyện và bổn phận cộng đoàn. Những trang tự thuật trình bày con đường tín thác, yêu mến qua các việc nhỏ hằng ngày.',
     'news_services/liturgy/documents/ns_lit_doc_19101997_stherese_en.html'),
    ('teresa-calcutta', 'Teresa of Calcutta', 'Têrêsa Calcutta', '1910–1997',
     'Care for the poorest', 'Chăm sóc người nghèo',
     'Born in Skopje, Teresa joined the Sisters of Loreto and went to India. She later founded the Missionaries of Charity in Calcutta. Her work brought care to people facing poverty, illness and abandonment.',
     'Sinh tại Skopje, Têrêsa gia nhập Dòng Loreto rồi đến Ấn Độ. Sau đó ngài lập Dòng Thừa Sai Bác Ái tại Calcutta để chăm sóc những người sống trong nghèo khó, bệnh tật và bị bỏ rơi.',
     'news_services/liturgy/saints/ns_lit_doc_20031019_madre-teresa_en.html'),
    ('andrew-dung-lac', 'Andrew Dũng-Lạc and the Vietnamese Martyrs', 'Anrê Dũng-Lạc và các Thánh Tử đạo Việt Nam', 'Martyrdoms: 1745–1862',
     'Witness and perseverance', 'Chứng tá và kiên trì',
     'The group canonized in 1988 includes 117 bishops, priests, religious and lay people from Vietnam and missionary communities. Andrew Dũng-Lạc was a Vietnamese priest. Their stories preserve the memory of Christian communities living through persecution.',
     'Nhóm được tuyên thánh năm 1988 gồm 117 giám mục, linh mục, tu sĩ và giáo dân Việt Nam cùng các nhà truyền giáo. Anrê Dũng-Lạc là linh mục người Việt. Những cuộc đời ấy lưu giữ ký ức về các cộng đoàn Kitô hữu trong thời bách hại.',
     'news_services/liturgy/saints/ns_lit_doc_19880619_martiri_vietnam_fr.html'),
    ('john-paul-ii', 'John Paul II', 'Gioan Phaolô II', '1920–2005',
     'Vocation and service', 'Ơn gọi và phục vụ',
     'Karol Wojtyła was born in Wadowice, Poland. During the German occupation he worked while preparing secretly for priesthood. Elected pope in 1978, he travelled widely and served until his death in 2005.',
     'Karol Wojtyła sinh tại Wadowice, Ba Lan. Trong thời Đức chiếm đóng, ngài vừa lao động vừa âm thầm chuẩn bị làm linh mục. Được bầu làm giáo hoàng năm 1978, ngài thực hiện nhiều chuyến thăm mục vụ và phục vụ đến khi qua đời năm 2005.',
     'content/john-paul-ii/en/biografia/documents/hf_jp-ii_spe_20190722_biografia.html'),
]

def main():
    path = ROOT / 'content/saints.json'
    items = json.loads(path.read_text(encoding='utf-8'))
    for ident, en, vi, dates, theme_en, theme_vi, story_en, story_vi, source in DATA:
        entry = dict(id=ident, name={'en': en, 'vi': vi}, tradition='catholic', dates=dates,
                     theme={'en': theme_en, 'vi': theme_vi}, story={'en': story_en, 'vi': story_vi},
                     commemoration={'en': 'Biographical profile · consult your local liturgical calendar for celebrations.',
                                    'vi': 'Hồ sơ tiểu sử · tra lịch phụng vụ địa phương để biết ngày cử hành.'},
                     source=VATICAN + source, image='', imageCredit='Lumen typographic monogram; not a historical portrait.', imageSource='',
                     editorial={'language': 'en/vi', 'kind': 'original summary based on linked source', 'reviewed': '2026-11-16'})
        previous = next((item for item in items if item['id'] == ident), {})
        if previous.get('image'):
            for field in ['image', 'imageCredit', 'imageSource', 'imageTitle', 'imageAlt',
                          'imageNote', 'imageRights', 'imageRightsUrl']:
                if field in previous:
                    entry[field] = previous[field]
        items = [item for item in items if item['id'] != ident] + [entry]
    path.write_text(json.dumps(items, ensure_ascii=False, indent=2), encoding='utf-8')
    print(len(items), 'sourced profiles')

if __name__ == '__main__': main()
