#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read-only MT6893 GCE/CMDQ DT ABI check for mtk_cmdq_drv_ext step 1.

Parses a decompiled .dts file (for example the dtc output of
dts/dtb_flat_0_64.dtb from the decompile-dtb CI job) and reports PASS, WARN
and GAP status for the vendor GCE/CMDQ DT ABI that must be validated before
touching mtk_cmdq_drv_ext. No source, stub or DT file is modified.
"""

import argparse
import re
import sys
from dataclasses import dataclass, field

REQUIRED_NODES = {
    "mailbox@10228000": "mediatek,mt6893-gce",
    "gce_mbox_sec@10228000": "mediatek,mailbox-gce-sec",
    "mailbox@10318000": "mediatek,mt6885-gce",
    "gce_mbox_m_sec@10318000": "mediatek,mailbox-gce-sec",
}

REQUIRED_COMPATIBLES = (
    "mediatek,mt6893-gce",
    "mediatek,mt6885-gce",
    "mediatek,mailbox-gce-sec",
)

# Documented gaps against stock Linux 6.18 mtk-cmdq-mailbox of_match_table
# (port_618/PROPRIETARY_BLOCKERS.md, section 1.2).
UPSTREAM_618_UNSUPPORTED = REQUIRED_COMPATIBLES

_STRING_RE = re.compile(r'"((?:[^"\\]|\\.)*)"')


@dataclass
class DtsNode:
    path: str
    name: str
    props: dict[str, str] = field(default_factory=dict)


def parse_dts(text: str) -> list[DtsNode]:
    """Parse dtc-style .dts text into nodes with their raw property values."""
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    nodes: list[DtsNode] = []
    stack: list[str] = []
    pending = ""

    for raw in text.splitlines():
        line = raw.strip()
        if "//" in line:
            line = line.split("//", 1)[0].strip()
        if not line:
            continue
        if pending:
            pending += " " + line
            if ";" not in pending:
                continue
            value, _, rest = pending.partition(";")
            _add_prop(nodes, stack, value)
            pending = rest.strip()
            if not pending:
                continue
            line = pending
            pending = ""

        if line.endswith("{"):
            name = line[:-1].strip().split(":", 1)[-1].strip()
            if not name:
                raise ValueError("empty node name before '{'")
            path = "/" + "/".join(p for p in stack + [name] if p and p != "/")
            nodes.append(DtsNode(path=path, name=name))
            stack.append(name)
        elif line in ("};", "}"):
            if not stack:
                raise ValueError("unmatched '}' in DTS")
            stack.pop()
        elif line.endswith(";"):
            _add_prop(nodes, stack, line[:-1].strip())
        else:
            pending = line

    if pending or stack:
        raise ValueError("unterminated property or node block in DTS")
    return nodes


def _add_prop(nodes: list[DtsNode], stack: list[str], entry: str) -> None:
    if not nodes or not entry:
        return
    key, sep, value = entry.partition("=")
    prop = key.strip()
    if not prop:
        return
    nodes[-1].props[prop] = value.strip() if sep else ""


def strings_in(value: str) -> list[str]:
    return _STRING_RE.findall(value)


def analyze(nodes: list[DtsNode]) -> tuple[list[tuple[str, str, str]], dict[str, int]]:
    """Return (results as (status, label, detail), counts by status)."""
    results: list[tuple[str, str, str]] = []
    by_name: dict[str, DtsNode] = {}
    for node in nodes:
        by_name.setdefault(node.name, node)

    # 1. Required GCE nodes and their expected compatibles.
    for name, expected in REQUIRED_NODES.items():
        node = by_name.get(name)
        if node is None:
            results.append(("GAP", f"node {name}", "not found in decompiled DT"))
        else:
            compat = strings_in(node.props.get("compatible", ""))
            if expected in compat:
                results.append(("PASS", f"node {name}", f"compatible {expected} at {node.path}"))
            else:
                results.append((
                    "GAP",
                    f"node {name}",
                    f"compatible {compat or 'none'}; expected {expected} at {node.path}",
                ))

    # 2. Required compatible strings across the whole DT.
    all_compat: dict[str, list[str]] = {}
    for node in nodes:
        for compat in strings_in(node.props.get("compatible", "")):
            all_compat.setdefault(compat, []).append(node.path)
    for compat in REQUIRED_COMPATIBLES:
        hits = all_compat.get(compat, [])
        if hits:
            results.append(("PASS", f"compatible {compat}", f"{len(hits)} node(s): {', '.join(hits[:3])}"))
        else:
            results.append(("GAP", f"compatible {compat}", "not found in decompiled DT"))

    # 3. Clocks: gce-timer presence and upstream 6.18 status.
    timer_nodes = [
        node.path for node in nodes
        if any("gce-timer" in s for s in strings_in(node.props.get("clock-names", "")))
    ]
    if timer_nodes:
        results.append(("PASS", "clock gce-timer", f"present in clock-names at {', '.join(timer_nodes)}"))
        results.append((
            "WARN",
            "clock gce-timer",
            "unmanaged upstream in 6.18 mtk-cmdq-mailbox; vendor clock handling required",
        ))
    else:
        results.append(("WARN", "clock gce-timer", "not present in clock-names; verify against GCE DT"))

    # 4. Sentinel priority and optional vendor properties.
    gce_nodes = [by_name[n] for n in REQUIRED_NODES if n in by_name]
    sentinel_nodes = [
        node.path for node in gce_nodes
        if re.search(r"\b0xffffffff\b", node.props.get("mboxes", ""), re.I)
    ]
    if sentinel_nodes:
        results.append((
            "PASS",
            "priority sentinel 0xffffffff",
            f"present in mboxes at {', '.join(sentinel_nodes)}; not managed upstream in 6.18",
        ))
    else:
        results.append((
            "WARN",
            "priority sentinel 0xffffffff",
            "not detected in GCE mboxes; verify sentinel priority ABI",
        ))

    thread_nodes = [
        node.path for node in nodes
        if "thread-count" in node.props or "mediatek,thread-count" in node.props
    ]
    if thread_nodes:
        results.append(("PASS", "thread-count", f"present at {', '.join(thread_nodes[:3])}"))
    else:
        results.append(("WARN", "thread-count", "not present in DT; verify thread count against GCE hardware"))

    subsys_props = ("gce-subsys", "mediatek,gce-subsys", "mediatek,gce-client-reg")
    for prop in subsys_props:
        hits = [node.path for node in nodes if prop in node.props]
        if hits:
            results.append(("PASS", f"property {prop}", f"{len(hits)} node(s), first: {hits[0]}"))
        else:
            results.append(("WARN", f"property {prop}", "not present in decompiled DT"))

    gce_scope = gce_nodes + [
        node for node in nodes
        if node not in gce_nodes
        and ("gce" in node.name.lower() or "cmdq" in node.name.lower())
    ]
    shift_props = [
        (node.path, prop)
        for node in gce_scope
        for prop in node.props
        if prop in ("shift", "control_by_sw", "mediatek,control_by_sw")
    ]
    if shift_props:
        results.append((
            "PASS",
            "properties shift / control_by_sw",
            f"{len(shift_props)} match(es): " + ", ".join(f"{p}:{n}" for p, n in shift_props[:3]),
        ))
    else:
        results.append((
            "WARN",
            "properties shift / control_by_sw",
            "not present in GCE/CMDQ nodes; MT6893 values remain unverified",
        ))

    # 5. Cross-check documented gaps against stock 6.18 mtk-cmdq-mailbox.
    for compat in UPSTREAM_618_UNSUPPORTED:
        results.append((
            "GAP",
            f"upstream 6.18 of_match_table: {compat}",
            "documented gap vs stock mtk-cmdq-mailbox; no upstream replacement yet",
        ))

    counts = {"PASS": 0, "WARN": 0, "GAP": 0}
    for status, _, _ in results:
        counts[status] += 1
    return results, counts


def self_test() -> int:
    """Minimal fixture checks: 3 compatibles, gce-timer, 0xffffffff sentinel."""
    fixture = """
    /dts-v1/;
    / {
        soc {
            mailbox@10228000 {
                compatible = "mediatek,mt6893-gce";
                #mbox-cells = <0x03>;
                clock-names = "gce\\0gce-timer";
                mboxes = <0x54 0x15 0xffffffff 0x01>;
            };
            gce_mbox_sec@10228000 {
                compatible = "mediatek,mailbox-gce-sec";
                mboxes = <0x54 0x0f 0xffffffff 0x01>;
            };
            mailbox@10318000 {
                compatible = "mediatek,mt6885-gce";
                clock-names = "gce\\0gce-timer";
            };
        };
    };
    """
    nodes = parse_dts(fixture)
    results, _ = analyze(nodes)
    labels = {(status, label) for status, label, _ in results}
    checks = [
        all(("PASS", f"compatible {c}") in labels for c in REQUIRED_COMPATIBLES),
        ("PASS", "clock gce-timer") in labels,
        ("PASS", "priority sentinel 0xffffffff") in labels,
        ("PASS", "node mailbox@10228000") in labels,
        ("GAP", "upstream 6.18 of_match_table: mediatek,mt6893-gce") in labels,
    ]
    # A fixture without the sentinel must not report it as present.
    empty = parse_dts("/ { soc { }; };")
    empty_results, _ = analyze(empty)
    empty_labels = {(status, label) for status, label, _ in empty_results}
    checks.append(("WARN", "priority sentinel 0xffffffff") in empty_labels)
    checks.append(("GAP", "node mailbox@10228000") in empty_labels)

    for index, ok in enumerate(checks, 1):
        print(f"[{'PASS' if ok else 'FAIL'}] self-test {index}")
    if all(checks):
        print("SELF-TEST OK")
        return 0
    print("SELF-TEST FAILED", file=sys.stderr)
    return 1


def main() -> int:
    ap = argparse.ArgumentParser(description="Read-only MT6893 GCE/CMDQ DT ABI check")
    ap.add_argument("dts", nargs="?", help="decompiled .dts file to inspect")
    ap.add_argument("--strict", action="store_true", help="exit 1 if any GAP is reported")
    ap.add_argument("--self-test", action="store_true", help="run built-in fixture self-test")
    args = ap.parse_args()

    if args.self_test:
        return self_test()
    if not args.dts:
        ap.error("a decompiled .dts file is required unless --self-test is used")

    try:
        with open(args.dts, "r", encoding="utf-8", errors="replace") as handle:
            text = handle.read()
        nodes = parse_dts(text)
    except (OSError, ValueError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2

    results, counts = analyze(nodes)
    print(f"MT6893 GCE/CMDQ DT ABI check: {args.dts} ({len(nodes)} nodes)")
    for status, label, detail in results:
        print(f"  [{status:<4}] {label}: {detail}")
    print(
        f"Summary: {counts['PASS']} pass, {counts['WARN']} warn, {counts['GAP']} gap"
    )
    print("Read-only check; no stub replacement is introduced.")
    return 1 if args.strict and counts["GAP"] else 0


if __name__ == "__main__":
    sys.exit(main())
