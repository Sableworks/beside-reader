#!/usr/bin/env python3
"""Write two short original crime EPUBs for Beside Reader."""

from __future__ import annotations

import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "samples"

EN_CHAPTERS = [
    (
        "The Quiet Ledger",
        """
<p>Mara Ellison reached the harbour office after midnight. Rain stitched the cobblestones, and the lantern above the door swung in a thin wind. She had not come for the view. A clerk had vanished, and the quiet ledger on his desk still held a fresh blot of ink.</p>
<p>The corridor smelled of wet wool and lamp oil. A noticeboard leaned beside a cracked window, and someone had pinned a timetable there with a bent nail. Mara counted the late boats and found one crossing that nobody had signed for. The omission was small. In this office, small omissions were how trouble began.</p>
<p>Inspector Hale waited beside the threshold. He did not smile. “You should not be here,” he said, though he stepped aside. Mara set her wet gloves on the sill and looked at the open book. Names, dates, and a column of sums that did not agree.</p>
<p>She asked who had last seen the clerk. Hale named a night watchman, a ferry boy, and a cashier who kept the petty cash. None of them had raised an alarm. The silence bothered her more than the empty chair. People in a harbour town usually talked too much, not too little.</p>
<p>The last line was unfinished. Someone had written <em>witness</em> and then stopped, as if the word itself were dangerous. Hale whispered that the clerk, Owen Pike, had promised to come to the rescue of a frightened cashier. By morning the cashier was gone as well.</p>
<p>Mara copied the unfinished line into her notebook. Outside, the tide knocked against the piles, patient and indifferent. She had the uneasy sense that the ledger was not a record of money alone. It was a list of people who had agreed to look away.</p>
""",
    ),
    (
        "A Borrowed Alibi",
        """
<p>They found Pike’s coat in a warehouse that smelled of tar and oranges. The pockets were empty, except for a brass key and a theatre ticket. Mara turned the ticket over. The seat number matched a box that had stayed dark for years.</p>
<p>The warehouse floor was swept too clean. A crate of oranges stood open, and one fruit had been cut and left to dry. Hale thought it was carelessness. Mara thought it was a signal, the kind people leave when they cannot risk a written note.</p>
<p>At the theatre, the usher remembered a woman in a grey veil. She had asked for the manager and left before the overture. “She looked calm,” the usher said. “Too calm for a person who needed a rescue.”</p>
<p>They walked the upper corridor and found the dark box unlocked. Dust lay on the rail, broken by a narrow handprint. On the seat was a programme from the previous winter, folded around a pawn ticket. The ticket named no jewel. It named a brass key.</p>
<p>Hale frowned at the word. He preferred facts to theatre. Yet the ledger kept returning to one figure: a payment marked only with the initial R. Mara suspected the initial belonged to the owner of the warehouse, a polite man who always arrived with an alibi.</p>
<p>The owner received them in a room full of clocks. He offered tea and a story about a delayed train. The story was tidy. Too tidy. Mara noticed a damp footprint near the hearth, and a second cup that had not been washed.</p>
<p>When they left, the owner stood at the window and watched the street. He did not wave. Mara heard one clock stop, then start again, as if the room itself had hesitated. She wrote the time in her notebook and underlined it twice.</p>
""",
    ),
    (
        "What the Tide Returned",
        """
<p>Before dawn the tide left a parcel on the steps below the harbour office. Inside was the missing ledger page, wrapped in oilcloth. The unfinished word had been completed in a different hand: <em>witness</em> was now followed by Mara’s own name.</p>
<p>A gull cried once and went quiet. Mara held the page to the lantern and saw faint pencil marks between the sums. They were not amounts. They were seat numbers, dates, and the initials of people who had visited the dark box. The threat was real, but it was also careless. Whoever wrote it wanted her frightened more than hidden.</p>
<p>Hale wanted to hide the page. Mara refused. If someone wished to frighten her, the threat had to be read in daylight. She copied the sums again and saw the pattern at last. The false payments were not theft. They were a map, and the map pointed to the theatre box.</p>
<p>They waited until the streetlamps went out. The city smelled of coal and bread. Hale checked the stair and found the side door unlatched, which was either luck or an invitation. Mara chose to treat it as both.</p>
<p>They climbed the narrow stair while the city still slept. Behind a loose panel they found Pike, bound but alive, and the cashier beside him. The owner of the warehouse stood in the doorway with the brass key. He had come too late to finish the lie.</p>
<p>Pike could barely speak. He said the cashier had discovered the false column and tried to warn him. The owner had offered them both a quiet disappearance and a story about the tide. The tide, inconveniently, had returned the page instead.</p>
<p>Mara did not feel triumphant. She felt the cold of the stair and the weight of the page. Hale closed the ledger and, for the first time that night, whispered a plain sentence: “You came to the rescue after all.”</p>
<p>By morning the harbour office was loud again. Clerks argued over boats, and the rain finally stopped. Mara left the copied page on Hale’s desk and walked home along the wet stones, already thinking about the next unfinished line.</p>
""",
    ),
]

DE_CHAPTERS = [
    (
        "Das stille Konto",
        """
<p>Lena Vogt kam nach Mitternacht am Hafenkontor an. Regen lag auf dem Pflaster, und die Laterne über der Tür schwankte im Wind. Sie war nicht wegen der Aussicht gekommen. Ein Schreiber war verschwunden, und das stille Kontobuch auf seinem Tisch trug noch einen frischen Fleck Tinte.</p>
<p>Der Gang roch nach nasser Wolle und Lampenöl. Ein Brett lehnte neben einem gesprungenen Fenster, und jemand hatte dort einen Fahrplan mit einem krummen Nagel befestigt. Lena zählte die späten Boote und fand eine Überfahrt, die niemand abgezeichnet hatte. Das Versäumnis war klein. In diesem Kontor begannen Schwierigkeiten oft mit kleinen Versäumnissen.</p>
<p>Kommissar Rehm wartete an der Schwelle. Er lächelte nicht. „Sie sollten nicht hier sein“, sagte er und trat dennoch zur Seite. Lena legte die nassen Handschuhe auf das Sims und sah in das offene Buch. Namen, Daten und eine Spalte mit Summen, die nicht zusammenpassten.</p>
<p>Sie fragte, wer den Schreiber zuletzt gesehen hatte. Rehm nannte einen Nachtwächter, einen Fährjungen und eine Kassiererin, die das Kleingeld verwahrte. Keiner von ihnen hatte Alarm geschlagen. Die Stille störte sie mehr als der leere Stuhl. In einer Hafenstadt redeten die Leute gewöhnlich zu viel, nicht zu wenig.</p>
<p>Die letzte Zeile war unvollendet. Jemand hatte <em>Zeuge</em> geschrieben und dann aufgehört, als wäre das Wort selbst gefährlich. Rehm flüsterte, der Schreiber Owen Pohl habe einer erschrockenen Kassiererin zu Hilfe kommen wollen. Am Morgen war auch die Kassiererin fort.</p>
<p>Lena schrieb die unvollendete Zeile in ihr Heft. Draußen schlug die Flut gegen die Pfähle, geduldig und gleichgültig. Sie hatte das ungute Gefühl, dass das Kontobuch nicht nur Geld verzeichnete. Es war eine Liste von Menschen, die beschlossen hatten, wegzusehen.</p>
""",
    ),
    (
        "Ein geliehenes Alibi",
        """
<p>Sie fanden Pohls Mantel in einem Lagerhaus, das nach Teer und Orangen roch. Die Taschen waren leer, bis auf einen Messingschlüssel und eine Theaterkarte. Lena drehte die Karte um. Die Platznummer gehörte zu einer Loge, die seit Jahren dunkel geblieben war.</p>
<p>Der Boden des Lagerhauses war zu sauber gefegt. Eine Kiste Orangen stand offen, und eine Frucht war aufgeschnitten und liegen gelassen worden. Rehm hielt das für Nachlässigkeit. Lena hielt es für ein Zeichen, wie Menschen es hinterlassen, wenn sie keine schriftliche Nachricht wagen.</p>
<p>Im Theater erinnerte sich der Platzanweiser an eine Frau mit grauem Schleier. Sie hatte nach dem Direktor gefragt und war vor der Ouvertüre gegangen. „Sie wirkte ruhig“, sagte er. „Zu ruhig für jemanden, der Hilfe brauchte.“</p>
<p>Sie gingen den oberen Gang entlang und fanden die dunkle Loge unverschlossen. Staub lag auf der Brüstung, unterbrochen von einem schmalen Handabdruck. Auf dem Sitz lag ein Programm vom vorigen Winter, gefaltet um einen Pfandschein. Der Schein nannte kein Schmuckstück. Er nannte einen Messingschlüssel.</p>
<p>Rehm runzelte die Stirn. Er mochte Tatsachen lieber als Theater. Doch das Kontobuch kehrte immer zu einer Zahl zurück: einer Zahlung, die nur mit dem Buchstaben R markiert war. Lena vermutete, der Buchstabe gehöre dem Besitzer des Lagerhauses, einem höflichen Mann, der stets mit einem Alibi erschien.</p>
<p>Der Besitzer empfing sie in einem Zimmer voller Uhren. Er bot Tee an und eine Geschichte von einem verspäteten Zug. Die Geschichte war ordentlich. Zu ordentlich. Lena sah einen feuchten Abdruck am Kamin und eine zweite Tasse, die niemand gespült hatte.</p>
<p>Als sie gingen, stand der Besitzer am Fenster und sah auf die Straße. Er winkte nicht. Lena hörte eine Uhr stehen bleiben und dann wieder anlaufen, als hätte der Raum selbst gezögert. Sie schrieb die Zeit in ihr Heft und unterstrich sie zweimal.</p>
""",
    ),
    (
        "Was die Flut zurückbrachte",
        """
<p>Vor der Dämmerung legte die Flut ein Päckchen auf die Stufen unter dem Hafenkontor. Darin lag die fehlende Seite, in Wachstuch gewickelt. Das unvollendete Wort war von einer anderen Hand ergänzt worden: Hinter <em>Zeuge</em> stand nun Lenas eigener Name.</p>
<p>Eine Möwe schrie einmal und verstummte. Lena hielt die Seite an die Laterne und sah blasse Bleistiftzeichen zwischen den Summen. Es waren keine Beträge. Es waren Platznummern, Daten und die Initialen von Menschen, die die dunkle Loge besucht hatten. Die Drohung war echt, aber auch nachlässig. Wer sie geschrieben hatte, wollte sie eher erschrecken als verstecken.</p>
<p>Rehm wollte die Seite verstecken. Lena weigerte sich. Wenn jemand sie erschrecken wollte, musste die Drohung bei Tageslicht gelesen werden. Sie schrieb die Summen noch einmal ab und sah endlich das Muster. Die falschen Zahlungen waren kein Diebstahl. Sie waren eine Karte, und die Karte zeigte auf die Theaterloge.</p>
<p>Sie warteten, bis die Straßenlaternen ausgingen. Die Stadt roch nach Kohle und Brot. Rehm prüfte die Treppe und fand die Seitentür unverschlossen, was entweder Glück oder eine Einladung war. Lena beschloss, es als beides zu behandeln.</p>
<p>Sie stiegen die schmale Treppe hinauf, während die Stadt noch schlief. Hinter einer losen Tafel fanden sie Pohl, gefesselt, aber lebendig, und neben ihm die Kassiererin. Der Besitzer des Lagerhauses stand in der Tür mit dem Messingschlüssel. Er war zu spät gekommen, um die Lüge zu vollenden.</p>
<p>Pohl konnte kaum sprechen. Er sagte, die Kassiererin habe die falsche Spalte entdeckt und versucht, ihn zu warnen. Der Besitzer habe ihnen beiden ein stilles Verschwinden und eine Geschichte über die Flut angeboten. Die Flut hatte die Seite jedoch zurückgebracht.</p>
<p>Lena fühlte keinen Triumph. Sie spürte die Kälte der Treppe und das Gewicht der Seite. Rehm schloss das Kontobuch und flüsterte zum ersten Mal in dieser Nacht einen schlichten Satz: „Sie sind doch noch zu Hilfe gekommen.“</p>
<p>Am Morgen war das Hafenkontor wieder laut. Schreiber stritten über Boote, und der Regen hörte endlich auf. Lena ließ die abgeschriebene Seite auf Rehms Tisch und ging über die nassen Steine nach Hause, schon mit dem Gedanken an die nächste unvollendete Zeile.</p>
""",
    ),
]


def chapter_xhtml(title: str, body: str, lang: str) -> str:
    return f"""<?xml version="1.0" encoding="utf-8"?>
<html xmlns="http://www.w3.org/1999/xhtml" xml:lang="{lang}" lang="{lang}">
<head><title>{title}</title></head>
<body>
<h1>{title}</h1>
{body}
</body>
</html>
"""


def write_epub(path: Path, title: str, lang: str, chapters: list[tuple[str, str]]) -> None:
    manifest = []
    spine = []
    files = {}
    for index, (chapter_title, body) in enumerate(chapters, start=1):
        name = f"chap{index}.xhtml"
        files[f"OEBPS/{name}"] = chapter_xhtml(chapter_title, body, lang)
        manifest.append(
            f'<item id="c{index}" href="{name}" media-type="application/xhtml+xml"/>'
        )
        spine.append(f'<itemref idref="c{index}"/>')
    files["OEBPS/content.opf"] = f"""<?xml version="1.0" encoding="utf-8"?>
<package xmlns="http://www.idpf.org/2007/opf" unique-identifier="bookid" version="2.0">
  <metadata xmlns:dc="http://purl.org/dc/elements/1.1/">
    <dc:title>{title}</dc:title>
    <dc:language>{lang}</dc:language>
    <dc:creator>Sableworks</dc:creator>
    <dc:identifier id="bookid">beside-reader-{path.stem}</dc:identifier>
  </metadata>
  <manifest>
    <item id="ncx" href="toc.ncx" media-type="application/x-dtbncx+xml"/>
    {''.join(manifest)}
  </manifest>
  <spine toc="ncx">{''.join(spine)}</spine>
</package>
"""
    nav = "\n".join(
        f'<navPoint id="n{i}" playOrder="{i}"><navLabel><text>{chapter_title}</text></navLabel><content src="chap{i}.xhtml"/></navPoint>'
        for i, (chapter_title, _) in enumerate(chapters, start=1)
    )
    files["OEBPS/toc.ncx"] = f"""<?xml version="1.0" encoding="utf-8"?>
<ncx xmlns="http://www.daisy.org/z3986/2005/ncx/" version="2005-1">
  <head><meta name="dtb:uid" content="beside-reader-{path.stem}"/></head>
  <docTitle><text>{title}</text></docTitle>
  <navMap>{nav}</navMap>
</ncx>
"""
    files["META-INF/container.xml"] = """<?xml version="1.0" encoding="utf-8"?>
<container version="1.0" xmlns="urn:oasis:names:tc:opendocument:xmlns:container">
  <rootfiles>
    <rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/>
  </rootfiles>
</container>
"""
    path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(path, "w") as archive:
        archive.writestr("mimetype", "application/epub+zip", compress_type=zipfile.ZIP_STORED)
        for name, content in files.items():
            archive.writestr(name, content)


def main() -> None:
    write_epub(OUT / "the-quiet-ledger.epub", "The Quiet Ledger", "en", EN_CHAPTERS)
    write_epub(OUT / "das-stille-konto.epub", "Das stille Konto", "de", DE_CHAPTERS)
    print("wrote", OUT / "the-quiet-ledger.epub")
    print("wrote", OUT / "das-stille-konto.epub")


if __name__ == "__main__":
    main()
