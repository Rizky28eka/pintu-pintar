import 'package:flutter_test/flutter_test.dart';
import 'package:pintu_pintar/main.dart';

void main() {
  testWidgets('menampilkan judul aplikasi', (tester) async {
    await tester.pumpWidget(const App());
    expect(find.text('Pintu Pintar'), findsOneWidget);
  });
}
