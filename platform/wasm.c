#include "../store_value.h"
#include <emscripten.h>

void writeHighScore(uint32_t high_score) {
	EM_ASM({
		let high_score = $0;
		document.cookie = `high_score=${high_score}`;
	}, high_score);
}

uint32_t readHighScore() {
	return EM_ASM_INT({	
		const prefix = "high_score=";
		var result = 0;
		document.cookie.split('; ').forEach((e) => {
			if (e.startsWith(prefix)) {
				result = unescape(e.slice(prefix.length));
			}
		});
		return result;
	});
}