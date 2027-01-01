"""`ahead` and `judge` of tools/pc/optionpairs.py as they were at 70c75b0365, word for word, before m7-optfast20a let the runs of the judging step be
played side by side: tests/test_optionpairs.py runs them with the tool's own helpers and holds the present ones to what they say. Not for any other use."""


def ahead(runner, checks, row, names, singles, ask):
    """Start the runs that judging this row will ask for, so that they run side by side; what is not started here `judge` starts itself."""
    of = {kind: {k for k in row if checks[k]["kind"] == kind} for kind in KINDS}
    try:
        plain = without(row, of["draws only"], ask)
        rests = [plain, *([without(row, of["draws only"] | of["changes time"], ask)] if of["changes time"] else []), *(drop(plain, k, ask) for k in of["changes play"])]
        firsts = [drop(row, k, ask) for k in row if k not in of["changes play"]]        # one route is mostly enough to see a difference
        seen = {k: drop(row, k, ask) for k in row if "seen" in checks[k]}
        for name in names:
            for rest in rests + smaller(row, singles) + (firsts if name == names[0] else []) + [r for k, r in seen.items() if name in checks[k]["seen"]]:
                runner.start(rest, name)
            for use in (checks[k]["used"][name] for k in used_on(checks, row, name)):
                if "twin" in use:
                    runner.start(plain, name, less=use["twin"])
    except SetupError:
        pass        # judge comes to the same place and says it


def judge(runner, checks, waits, row, names, singles, ask):
    """[(route, finding)] of a row; `singles`: the rows of one option, whose dropped sound a row that holds them may reach."""
    out = []
    of = {kind: {k for k in row if checks[k]["kind"] == kind} for kind in KINDS}
    plain = without(row, of["draws only"], ask)
    base = without(row, of["draws only"] | of["changes time"], ask)
    for rest, gone in ((plain, of["draws only"]), (base, of["draws only"] | of["changes time"])):
        if gone & set(rest):
            out.append(("all", f"GAP: {', '.join(sorted(gone & set(rest)))} cannot be taken out, another option needs it, so it is not compared"))
    allowed = smaller(row, singles)
    for name in names:
        run = runner.get(row, name)
        found = wrong_with(run)
        if not found:
            for ref_row, wanted, how in ((plain, bool(of["draws only"]), lambda r, ref: [f"not as without its drawing options: {f}" for f in every_pass(r, ref)]),
                                         (base, bool(of["changes time"]), lambda r, ref: at_marks(r, ref, runner.routes[name], waits))):
                if wanted:
                    ref, bad = compared(runner, ref_row, name)
                    found += bad or how(run, ref)
            found += played(runner, checks, waits, row, plain, name, run, ask)
            if not used_on(checks, row, name):      # else the option may be somewhere else at a mark, which its test judges
                found += not_there(run, runner.routes[name])
            if allowed and "dropped" in run:
                refs = [compared(runner, s, name) for s in allowed]
                bad = [f for _, why in refs for f in why]
                drops = [ref.get("dropped") for ref, _ in refs if ref]
                if bad:
                    found += [f for f in bad if f not in found]
                elif None in drops:
                    found.append("GAP: a run with fewer options has no count of dropped sound")
                elif run["dropped"] > max(drops):
                    found.append(f"{run['dropped']} sound frames dropped, {max(drops)} at most with fewer options")
        out += [(name, f) for f in found]
    out += none_between(runner, row, names) if not out else []
    for key in sorted(row) if not out else []:      # does each option still do something beside the others?
        draws, plays = (checks[key]["kind"] == k for k in ("draws only", "changes play"))
        less, same = drop(plain if plays else row, key, ask), True
        for name in [n for n in names if not plays or key in used_on(checks, row, n)]:
            run, (ref, bad) = runner.get(row, name), compared(runner, less, name)
            if bad:
                out += [(name, f) for f in bad]
                same = None
                break
            same = same and (plays or run["end"]["hash"] == ref["end"]["hash"]) and (draws or not every_pass(run, ref))
            if not same:
                break
        if same is None:
            continue
        by = hidden_by(checks, row, key)
        if idle := idle_quality(row, runner.off) if key == "graphics.upscaler_quality" else None:
            if not same:
                out.append(("all", f"{key}={row[key]} has to show nothing at {idle}, where every quality draws as large (idle_quality), and does"))
            continue
        if idle := idle_resolution(row, runner.off, [s for n in names for s in runner.get(row, n)["end"].get("shown") or []]) if key == "graphics.resolution" else None:
            if not same:
                out.append(("all", f"{key}={row[key]} has to show nothing beside {idle}, which draws as large at Original (idle_resolution), and does"))
            continue
        if needs_room(checks, f"{key}={row[key]}") or needs_room(checks, by):
            # a value that draws only where the picture grows in the window, or one that such a value hides: judged apart for the pictures
            # that had a larger place in this row's runs and for the others
            if needs_room(checks, f"{key}={row[key]}") and by:
                out.append(("all", f"GAP: {key}={row[key]} draws only where the picture grows (`grows`) and is hidden by {by} (`hidden`): the "
                                   "tool has no rule for both"))
            else:
                out += placed(runner, row, less, names, key, by, show)
            continue
        if row[key] in checks[key].get("same", {}):
            if not same:
                out.append(("all", f"{key}={row[key]} has to be as {show(less)} here (`same` in the checks file), and is not"))
        elif by:
            if not same:
                out.append(("all", f"{key}={row[key]} has to show nothing beside {by} (`hidden` in the checks file), and does"))
        elif same:
            out.append(("all", f"GAP: {'no picture' if draws else 'nothing'} is another one than with {show(less)}, so nothing shows that {key} ran"))
        else:
            for name, where in ((n, w) for n, w in checks[key].get("seen", {}).items() if n in names):
                (ref, bad), run = compared(runner, less, name), runner.get(row, name)
                why = bad[0] if bad else not_seen(run, ref, where["from"])
                if why:
                    out.append((name, f"{key}={row[key]} has to be seen here from {where['from']} on (`seen` in the checks file: {where['why']}): "
                                      f"{why}{'' if bad or why.startswith('GAP') else f' than with {show(less)}'}"))
    return out
