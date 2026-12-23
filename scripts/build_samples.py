#!/usr/bin/env python3
"""Write original showcase EPUBs for Beside Reader."""

from __future__ import annotations

import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "samples"

EN_CHAPTERS = [
    (
        "The Glass Key",
        """
<p>Mara Ellison reached the harbour museum after midnight. Rain stitched the cobblestones, and the lantern above the door swung in a thin wind. She had not come for the view. A junior curator had vanished, and a glass key lay in the donations box beside a fresh blot of ink.</p>
<p>The corridor smelled of wet wool and lamp oil. A noticeboard leaned beside a cracked window, and someone had pinned a timetable there with a bent nail. Mara counted the late boats and found one crossing that nobody had signed for. The omission was small. In this town, small omissions were how trouble began.</p>
<p>Inspector Hale waited beside the threshold. He did not smile. “You should not be here,” he said, though he stepped aside. Mara set her wet gloves on the sill and held the key to the light. It was colder than glass had any right to be.</p>
<p>She asked who had last seen the curator. Hale named a night watchman, a ferry boy, and a cashier who kept the petty cash. None of them had raised an alarm. The silence bothered her more than the empty office. People in a harbour town usually talked too much, not too little.</p>
<p>The note under the key was unfinished. Someone had written <em>witness</em> and then stopped, as if the word itself were dangerous. Hale whispered that the curator, Owen Pike, had promised to come to the rescue of a frightened cashier. By morning the cashier was gone as well.</p>
<p>Mara copied the unfinished line into her notebook. Outside, the tide knocked against the piles, patient and indifferent. She had the uneasy sense that the key was not a museum curiosity. It was an invitation from someone who wanted her to look, and then to keep quiet.</p>
""",
    ),
    (
        "A Cabinet Without a Number",
        """
<p>They found Pike’s coat in a warehouse that smelled of tar and oranges. The pockets were empty, except for a brass token and a theatre ticket. Mara turned the ticket over. The seat number matched a box that had stayed dark for years.</p>
<p>The warehouse floor was swept too clean. A crate of oranges stood open, and one fruit had been cut and left to dry. Hale thought it was carelessness. Mara thought it was a signal, the kind people leave when they cannot risk a written note.</p>
<p>At the museum, the night watchman remembered a woman in a grey veil. She had asked for the director and left before the late ferry. “She looked calm,” he said. “Too calm for a person who needed a rescue.”</p>
<p>They walked the upper gallery and found a cabinet that was missing from every plan. Dust lay on the rail, broken by a narrow handprint. The glass key turned. Inside was a ledger with a column of sums that did not agree, and a pawn ticket that named no jewel. It named a brass token.</p>
<p>Hale frowned at the word. He preferred facts to theatre. Yet the ledger kept returning to one figure: a payment marked only with the initial R. Mara suspected the initial belonged to the owner of the warehouse, a polite man who always arrived with an alibi.</p>
<p>The owner received them in a room full of clocks. He offered tea and a story about a delayed train. The story was tidy. Too tidy. Mara noticed a damp footprint near the hearth, and a second cup that had not been washed.</p>
<p>When they left, the owner stood at the window and watched the street. He did not wave. Mara heard one clock stop, then start again, as if the room itself had hesitated. She wrote the time in her notebook and underlined it twice.</p>
""",
    ),
    (
        "The Name on the Ticket",
        """
<p>The cashier’s sister waited under the awning of a closed bakery. She would not come inside. “They told me Lena had gone to visit an aunt,” she said. “Lena has no aunt.” She pressed a damp envelope into Mara’s hand and walked away before Hale could ask a second question.</p>
<p>Inside the envelope was a photograph of the dark theatre box, and a list of dates. Each date matched a night when the museum alarm had been switched off for “maintenance.” Pike had signed two of those nights. The third signature was a careful imitation.</p>
<p>Mara compared the imitation with the warehouse owner’s receipt. The loops were the same. Hale wanted a warrant at once. Mara wanted the cashier alive. A warrant would warn the man with the clocks, and a warning was how people vanished in this town.</p>
<p>They went back to the gallery after the last visitor left. The glass key was still cold. Behind the ledger they found a second note, written in the cashier’s hurried hand: <em>If I do not come to the rescue of the truth, nobody will.</em> The sentence was unfinished, but the meaning was not.</p>
<p>Hale checked the side door and found it unlatched, which was either luck or an invitation. Mara chose to treat it as both. Rain began again, quieter this time, as if the harbour itself were listening.</p>
""",
    ),
    (
        "What the Tide Returned",
        """
<p>Before dawn the tide left a parcel on the museum steps. Inside was the missing ledger page, wrapped in oilcloth. The unfinished word had been completed in a different hand: <em>witness</em> was now followed by Mara’s own name.</p>
<p>A gull cried once and went quiet. Mara held the page to the lantern and saw faint pencil marks between the sums. They were not amounts. They were seat numbers, dates, and the initials of people who had visited the dark box. The threat was real, but it was also careless. Whoever wrote it wanted her frightened more than hidden.</p>
<p>Hale wanted to hide the page. Mara refused. If someone wished to frighten her, the threat had to be read in daylight. She copied the sums again and saw the pattern at last. The false payments were not theft. They were a map, and the map pointed to the theatre box.</p>
<p>They waited until the streetlamps went out. The city smelled of coal and bread. Hale checked the stair and found the side door unlatched. Mara climbed the narrow stair while the city still slept. Behind a loose panel they found Pike, bound but alive, and the cashier beside him.</p>
<p>The owner of the warehouse stood in the doorway with the brass token. He had come too late to finish the lie. Pike could barely speak. He said the cashier had discovered the false column and tried to warn him. The owner had offered them both a quiet disappearance and a story about the tide. The tide, inconveniently, had returned the page instead.</p>
<p>Mara did not feel triumphant. She felt the cold of the stair and the weight of the page. Hale closed the ledger and, for the first time that night, whispered a plain sentence: “You came to the rescue after all.”</p>
<p>By morning the harbour museum was loud again. Clerks argued over boats, and the rain finally stopped. Mara left the copied page on Hale’s desk and walked home along the wet stones, already thinking about the next unfinished line.</p>
""",
    ),
]

DE_CHAPTERS = [
    (
        "Der gläserne Schlüssel",
        """
<p>Lena Vogt kam nach Mitternacht am Hafenmuseum an. Regen lag auf dem Pflaster, und die Laterne über der Tür schwankte im Wind. Sie war nicht wegen der Aussicht gekommen. Ein junger Kurator war verschwunden, und ein gläserner Schlüssel lag in der Spendenbox neben einem frischen Fleck Tinte.</p>
<p>Der Gang roch nach nasser Wolle und Lampenöl. Ein Brett lehnte neben einem gesprungenen Fenster, und jemand hatte dort einen Fahrplan mit einem krummen Nagel befestigt. Lena zählte die späten Boote und fand eine Überfahrt, die niemand abgezeichnet hatte. Das Versäumnis war klein. In dieser Stadt begannen Schwierigkeiten oft mit kleinen Versäumnissen.</p>
<p>Kommissar Rehm wartete an der Schwelle. Er lächelte nicht. „Sie sollten nicht hier sein“, sagte er und trat dennoch zur Seite. Lena legte die nassen Handschuhe auf das Sims und hielt den Schlüssel ins Licht. Er war kälter, als Glas sein durfte.</p>
<p>Sie fragte, wer den Kurator zuletzt gesehen hatte. Rehm nannte einen Nachtwächter, einen Fährjungen und eine Kassiererin, die das Kleingeld verwahrte. Keiner von ihnen hatte Alarm geschlagen. Die Stille störte sie mehr als das leere Büro. In einer Hafenstadt redeten die Leute gewöhnlich zu viel, nicht zu wenig.</p>
<p>Der Zettel unter dem Schlüssel war unvollendet. Jemand hatte <em>Zeuge</em> geschrieben und dann aufgehört, als wäre das Wort selbst gefährlich. Rehm flüsterte, der Kurator Owen Pohl habe einer erschrockenen Kassiererin zu Hilfe kommen wollen. Am Morgen war auch die Kassiererin fort.</p>
<p>Lena schrieb die unvollendete Zeile in ihr Heft. Draußen schlug die Flut gegen die Pfähle, geduldig und gleichgültig. Sie hatte das ungute Gefühl, dass der Schlüssel kein Museumsstück war. Er war eine Einladung von jemandem, der wollte, dass sie hinsah und dann schwieg.</p>
""",
    ),
    (
        "Ein Schrank ohne Nummer",
        """
<p>Sie fanden Pohls Mantel in einem Lagerhaus, das nach Teer und Orangen roch. Die Taschen waren leer, bis auf eine Messingmarke und eine Theaterkarte. Lena drehte die Karte um. Die Platznummer gehörte zu einer Loge, die seit Jahren dunkel geblieben war.</p>
<p>Der Boden des Lagerhauses war zu sauber gefegt. Eine Kiste Orangen stand offen, und eine Frucht war aufgeschnitten und liegen gelassen worden. Rehm hielt das für Nachlässigkeit. Lena hielt es für ein Zeichen, wie Menschen es hinterlassen, wenn sie keine schriftliche Nachricht wagen.</p>
<p>Im Museum erinnerte sich der Nachtwächter an eine Frau mit grauem Schleier. Sie hatte nach dem Direktor gefragt und war vor der späten Fähre gegangen. „Sie wirkte ruhig“, sagte er. „Zu ruhig für jemanden, der Hilfe brauchte.“</p>
<p>Sie gingen die obere Galerie entlang und fanden einen Schrank, der auf keinem Plan stand. Staub lag auf der Leiste, unterbrochen von einem schmalen Handabdruck. Der gläserne Schlüssel drehte sich. Darin lag ein Kontobuch mit einer Spalte, die nicht zusammenpasste, und ein Pfandschein, der kein Schmuckstück nannte. Er nannte eine Messingmarke.</p>
<p>Rehm runzelte die Stirn. Er mochte Tatsachen lieber als Theater. Doch das Kontobuch kehrte immer zu einer Zahl zurück: einer Zahlung, die nur mit dem Buchstaben R markiert war. Lena vermutete, der Buchstabe gehöre dem Besitzer des Lagerhauses, einem höflichen Mann, der stets mit einem Alibi erschien.</p>
<p>Der Besitzer empfing sie in einem Zimmer voller Uhren. Er bot Tee an und eine Geschichte von einem verspäteten Zug. Die Geschichte war ordentlich. Zu ordentlich. Lena sah einen feuchten Abdruck am Kamin und eine zweite Tasse, die niemand gespült hatte.</p>
<p>Als sie gingen, stand der Besitzer am Fenster und sah auf die Straße. Er winkte nicht. Lena hörte eine Uhr stehen bleiben und dann wieder anlaufen, als hätte der Raum selbst gezögert. Sie schrieb die Zeit in ihr Heft und unterstrich sie zweimal.</p>
""",
    ),
    (
        "Der Name auf der Karte",
        """
<p>Die Schwester der Kassiererin wartete unter dem Vordach einer geschlossenen Bäckerei. Sie wollte nicht hereinkommen. „Man sagte mir, Mara sei zu einer Tante gefahren“, sagte sie. „Mara hat keine Tante.“ Sie drückte Lena einen feuchten Umschlag in die Hand und ging, bevor Rehm eine zweite Frage stellen konnte.</p>
<p>Im Umschlag lag ein Foto der dunklen Theaterloge und eine Liste mit Daten. Jedes Datum passte zu einer Nacht, in der der Museumsalarm wegen „Wartung“ ausgeschaltet worden war. Pohl hatte zwei dieser Nächte unterschrieben. Die dritte Unterschrift war eine sorgfältige Nachahmung.</p>
<p>Lena verglich die Nachahmung mit der Quittung des Lagerhausbesitzers. Die Schleifen waren dieselben. Rehm wollte sofort einen Durchsuchungsbefehl. Lena wollte die Kassiererin lebend. Ein Befehl hätte den Mann mit den Uhren gewarnt, und eine Warnung war in dieser Stadt der Anfang vom Verschwinden.</p>
<p>Sie kehrten nach dem letzten Besucher in die Galerie zurück. Der gläserne Schlüssel war noch kalt. Hinter dem Kontobuch fanden sie einen zweiten Zettel in der eiligen Schrift der Kassiererin: <em>Wenn ich der Wahrheit nicht zu Hilfe komme, tut es niemand.</em> Der Satz war unvollendet, der Sinn nicht.</p>
<p>Rehm prüfte die Seitentür und fand sie unverschlossen, was entweder Glück oder eine Einladung war. Lena beschloss, es als beides zu behandeln. Der Regen begann von neuem, diesmal leiser, als lausche der Hafen selbst.</p>
""",
    ),
    (
        "Was die Flut zurückbrachte",
        """
<p>Vor der Dämmerung legte die Flut ein Päckchen auf die Stufen des Museums. Darin lag die fehlende Seite, in Wachstuch gewickelt. Das unvollendete Wort war von einer anderen Hand ergänzt worden: Hinter <em>Zeuge</em> stand nun Lenas eigener Name.</p>
<p>Eine Möwe schrie einmal und verstummte. Lena hielt die Seite an die Laterne und sah blasse Bleistiftzeichen zwischen den Summen. Es waren keine Beträge. Es waren Platznummern, Daten und die Initialen von Menschen, die die dunkle Loge besucht hatten. Die Drohung war echt, aber auch nachlässig. Wer sie geschrieben hatte, wollte sie eher erschrecken als verstecken.</p>
<p>Rehm wollte die Seite verstecken. Lena weigerte sich. Wenn jemand sie erschrecken wollte, musste die Drohung bei Tageslicht gelesen werden. Sie schrieb die Summen noch einmal ab und sah endlich das Muster. Die falschen Zahlungen waren kein Diebstahl. Sie waren eine Karte, und die Karte zeigte auf die Theaterloge.</p>
<p>Sie warteten, bis die Straßenlaternen ausgingen. Die Stadt roch nach Kohle und Brot. Rehm prüfte die Treppe und fand die Seitentür unverschlossen. Lena stieg die schmale Treppe hinauf, während die Stadt noch schlief. Hinter einer losen Tafel fanden sie Pohl, gefesselt, aber lebendig, und neben ihm die Kassiererin.</p>
<p>Der Besitzer des Lagerhauses stand in der Tür mit der Messingmarke. Er war zu spät gekommen, um die Lüge zu vollenden. Pohl konnte kaum sprechen. Er sagte, die Kassiererin habe die falsche Spalte entdeckt und versucht, ihn zu warnen. Der Besitzer habe ihnen beiden ein stilles Verschwinden und eine Geschichte über die Flut angeboten. Die Flut hatte die Seite jedoch zurückgebracht.</p>
<p>Lena fühlte keinen Triumph. Sie spürte die Kälte der Treppe und das Gewicht der Seite. Rehm schloss das Kontobuch und flüsterte zum ersten Mal in dieser Nacht einen schlichten Satz: „Sie sind doch noch zu Hilfe gekommen.“</p>
<p>Am Morgen war das Hafenmuseum wieder laut. Schreiber stritten über Boote, und der Regen hörte endlich auf. Lena ließ die abgeschriebene Seite auf Rehms Tisch und ging über die nassen Steine nach Hause, schon mit dem Gedanken an die nächste unvollendete Zeile.</p>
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
    for old in OUT.glob("*.epub"):
        old.unlink()
    write_epub(OUT / "the-glass-key.epub", "The Glass Key", "en", EN_CHAPTERS)
    write_epub(OUT / "der-glaeserne-schluessel.epub", "Der gläserne Schlüssel", "de", DE_CHAPTERS)
    print("wrote", OUT / "the-glass-key.epub")
    print("wrote", OUT / "der-glaeserne-schluessel.epub")


if __name__ == "__main__":
    main()
