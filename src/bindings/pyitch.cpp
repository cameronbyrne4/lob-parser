#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "itch/lob_engine.hpp"
#include "itch/price_ladder.hpp"

namespace py = pybind11;
using namespace itch;

// Default engine type for Python bindings: production-sized order map.
using PyEngine = LOBEngine<(1u << 20)>;

PYBIND11_MODULE(pyitch, m) {
    m.doc() = "Python bindings for the ITCH LOB engine";

    py::class_<PriceLevel>(m, "PriceLevel")
        .def_property_readonly("price", [](const PriceLevel& lvl) { return lvl.price; })
        .def_property_readonly("total_qty", [](const PriceLevel& lvl) { return lvl.total_qty; })
        .def_property_readonly("order_count", [](const PriceLevel& lvl) { return lvl.order_count; });

    py::class_<LOB>(m, "LOB")
        .def_property_readonly("best_bid_price", [](const LOB& lob) { return lob.best_bid_price; })
        .def_property_readonly("best_ask_price", [](const LOB& lob) { return lob.best_ask_price; })
        .def_property("tick_size",
                      [](const LOB& lob) { return lob.tick_size; },
                      [](LOB& lob, std::int64_t v) { lob.tick_size = v; })
        .def("price_to_index", &LOB::price_to_index,
             py::arg("side"), py::arg("price"))
        .def("bid_level", [](LOB& lob, std::size_t idx) -> const PriceLevel& {
            if (idx >= LOB::DEPTH) throw std::out_of_range("bid_level index out of range");
            return lob.bids[idx];
        }, py::return_value_policy::reference)
        .def("ask_level", [](LOB& lob, std::size_t idx) -> const PriceLevel& {
            if (idx >= LOB::DEPTH) throw std::out_of_range("ask_level index out of range");
            return lob.asks[idx];
        }, py::return_value_policy::reference);

    py::class_<PyEngine>(m, "LOBEngine")
        .def(py::init<>())
        .def("process_message", [](PyEngine& e, py::bytes raw) {
            std::string_view sv = raw;
            std::span<const std::byte> span(
                reinterpret_cast<const std::byte*>(sv.data()),
                sv.size());
            e.process_message(span);
        })
        .def("lob", [](PyEngine& e) -> const LOB& { return e.lob(); },
             py::return_value_policy::reference);
}


