#!/usr/bin/env python3
"""Prints a complete large .cpp for one expression-macro example.

    gen_large.py <example> <count>

Each example task adds its own subcommand; none exist yet.
"""
import argparse
import sys


def main(argv):
    parser = argparse.ArgumentParser(
        description="Print a generated stress .cpp for an expression-macro example.")
    sub = parser.add_subparsers(dest="example", metavar="<example>")
    sub.required = True
    parser.parse_args(argv)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
