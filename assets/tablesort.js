// Click a column header to sort a table; type in a filter box to hide the rows that do not match.
document$.subscribe(function () {
  document.querySelectorAll("article table.sortable").forEach(function (table) {
    new Tablesort(table);
  });
  document.querySelectorAll("article input.cov-filter").forEach(function (input) {
    var table = document.getElementById(input.dataset.table);
    if (!table) {
      return;
    }
    var rows = Array.prototype.slice.call(table.tBodies[0].rows);
    var texts = rows.map(function (row) {
      return row.textContent.toLowerCase();
    });
    input.addEventListener("input", function () {
      var words = input.value.toLowerCase().split(/\s+/).filter(Boolean);
      rows.forEach(function (row, i) {
        var show = words.every(function (w) {
          return texts[i].indexOf(w) !== -1;
        });
        row.style.display = show ? "" : "none";
      });
    });
  });
});
