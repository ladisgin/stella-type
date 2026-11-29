binary=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

check_program() {
  name=$1
  expected=$2
  status=0
  "$binary" > "$tmp/out" 2> "$tmp/err" || status=$?
  if [ "$expected" = ok ]; then
    if [ "$status" -eq 0 ] && [ ! -s "$tmp/out" ] && [ ! -s "$tmp/err" ]; then return; fi
  elif [ "$status" -ne 0 ] && [ ! -s "$tmp/out" ]; then
    case "$expected" in
      failure)
        # The caller checks the parser-specific diagnostic.
        if [ -s "$tmp/err" ]; then return; fi
        ;;
      ERROR_*)
        actual=$(grep -Eo '[[:alnum:]_]+' "$tmp/err" | grep '^ERROR_' || :)
        if ! sed "s/$expected//g" "$tmp/err" | grep -q '[^[:space:][:punct:]]'; then
          echo "$name: missing diagnostic description" >&2
          exit 1
        fi
        if [ "$actual" = "$expected" ]; then return; fi
        ;;
      *) if [ "$(cat "$tmp/err")" = "$expected" ]; then return; fi ;;
    esac
  fi
  echo "$name: expected $expected, exit status $status" >&2
  cat "$tmp/out" "$tmp/err" >&2
  exit 1
}

check() {
  check_program "$1" "$2" <<EOF
language core;
$3
EOF
}
